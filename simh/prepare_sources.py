#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Layer812 and contributors
"""Prepare the R42 SIMH translation-unit inputs from a user-supplied pinned checkout.
Source staging only: no network, no NuttX modification, no compiler, no flash.
ROM headers are not distributed here; explicit --with-rom-headers is required
to use the user's upstream checkout's authorized KA630 and XQ firmware headers.
"""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
MANIFEST = json.loads((HERE / "SOURCE_CLOSURE.json").read_text())

def git_blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()

def get_blob(upstream, entry):
    # Read the exact pinned object rather than a possibly locally edited worktree.
    data = subprocess.check_output(["git", "-C", str(upstream), "show",
                                    MANIFEST["upstream"]["commit"] + ":" + entry["path"]])
    if git_blob(data) != entry["blob"]:
        raise ValueError("Upstream blob mismatch: " + entry["path"])
    return data

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--upstream", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--with-rom-headers", action="store_true",
                    help="I have permission to use the required upstream ROM headers locally")
    a = ap.parse_args()
    upstream, out = a.upstream.resolve(), a.output.resolve()
    if out.exists() or out == ROOT or ROOT in out.parents or upstream in out.parents:
        ap.error("Use a new output directory outside both repositories")
    if not a.with_rom_headers:
        ap.error("ROM headers are not supplied. Use --with-rom-headers only if authorized to use the pinned upstream ROM data locally.")
    head = subprocess.check_output(["git", "-C", str(upstream), "rev-parse", "HEAD"], text=True).strip()
    if head != MANIFEST["upstream"]["commit"]:
        ap.error("Check out the exact upstream Open SIMH commit from SOURCE_CLOSURE.json")
    # Verify all requested input blobs before creating the output directory.
    external = {x["path"]: get_blob(upstream, x) for x in
                MANIFEST["external_files"] + MANIFEST["rom_headers_not_distributed"]}
    out.mkdir(parents=True)
    try:
        for name, data in external.items():
            p = out / "upstream" / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(data)
        for name in MANIFEST["overlay_files"]:
            target = out / "upstream" / name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(HERE / "overlay" / name, target)
        shutil.copytree(HERE / "native", out / "native")
        paths = []
        for name in MANIFEST["native_translation_units"]:
            p = (ROOT / "nuttx_bsd_singleuser" / "src" / name[4:]
                 if name.startswith("app/") else out / name)
            if not p.is_file():
                raise FileNotFoundError(p)
            paths.append(p.as_posix())
        if len(paths) != 47 or len(set(paths)) != 47:
            raise ValueError("Unexpected VAX source closure")
        includes = [out / "upstream", out / "upstream" / "VAX",
                    out / "upstream" / "PDP11", ROOT / "nuttx_bsd_singleuser" / "src",
                    out / "native"]
        lines = ["# Source stage only. Separate NuttX host port required.",
                 "set(SIMHP4_NUTTX_VAX_SOURCES"] + ['  "' + p + '"' for p in paths] + [")",
                 "set(SIMHP4_NUTTX_VAX_INCLUDE_DIRS"] + ['  "' + p.as_posix() + '"' for p in includes] + [
                 ")", "set(SIMHP4_STAGE_HAS_TAP TRUE)", ""]
        (out / "NUTTX_VAX_SOURCE_CLOSURE.cmake").write_text("\n".join(lines), encoding="utf-8")
    except Exception:
        shutil.rmtree(out)
        raise
    print("47 SIMH translation units staged. No native build or flash performed.")

if __name__ == "__main__":
    main()
