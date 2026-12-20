#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Layer812 and contributors
"""Real R28 Hosted/RPC source with simulated SDIO; not a hardware test."""
from pathlib import Path
import subprocess
import tempfile
root=Path(__file__).resolve().parents[1]
src=root/"c6"
with tempfile.TemporaryDirectory(prefix="simhbsd_r28_") as t:
    for name in ("scan","sta"):
        exe=Path(t)/name
        subprocess.run(["cc","-std=c11","-Wall","-Wextra","-Werror",
            "-fsanitize=undefined", "-I"+str(src),
            *[str(src/f) for f in ("pxc6_scan.c","hosted_v1.c","tab5_scan_proto_r10.c")],
            str(root/"tests"/("test_r28_c6_"+name+".c")),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
