#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Layer812 and contributors
"""Package only the owner-tested R10 LCD AUTO FIX1 app. No build, flash or SD access."""
import argparse
import hashlib
import json
import os
from pathlib import Path

APP_SHA = "d16a65060a598aff2ac0c1ee10c2ee6e20fac396165bec40f0f6c6721d4508e2"
APP_BYTES = 1459296
APP_OFFSET = 0x2000
FLASH_BYTES = 16 * 1024 * 1024
NAME = "bsdM5_R10_FIX1_ST7121_ST7123_16MB_M5Burner.bin"
DEFAULT = Path(r"F:\build\tmp\BSDM5_R10_LCD_AUTO_FIX1_COM7_20261230-224843_85cc8815\output\nuttx.bin")

def need(condition, message):
    if not condition:
        raise RuntimeError(message)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def package(source, output_dir):
    app = source.read_bytes()
    need(len(app) == APP_BYTES and app[:1] == b"\xe9" and digest(app) == APP_SHA,
         "Not the exact tested R10 FIX1 app; stop, do not substitute another binary")
    need(APP_OFFSET + len(app) <= FLASH_BYTES, "App exceeds flash")
    output_dir.mkdir(parents=True, exist_ok=True)
    dest = output_dir / NAME
    receipt = output_dir / (NAME + ".json")
    temp = output_dir / (NAME + ".tmp")
    need(not any(x.exists() for x in (dest, receipt, temp)), "Output already exists; no overwrite")
    image = b"\xff" * APP_OFFSET + app + b"\xff" * (FLASH_BYTES - APP_OFFSET - len(app))
    owned_temp = False
    try:
        with temp.open("xb") as f:
            owned_temp = True
            f.write(image)
            f.flush()
            os.fsync(f.fileno())
        got = temp.read_bytes()
        need(len(got) == FLASH_BYTES and got == image and
             digest(got[APP_OFFSET:APP_OFFSET+APP_BYTES]) == APP_SHA,
             "Package verification failure")
        # Independent .bin checksum; don't claim that a padded full image booted.
        need(not dest.exists() and not receipt.exists(), "Output appeared while packaging")
        temp.rename(dest)
        owned_temp = False
        info = {"profile":"R10 LCD AUTO FIX1", "input_sha256":APP_SHA,
                "input_bytes":APP_BYTES, "input_hardware":"owner-reported app-only tests on ST7121 and ST7123",
                "package":dest.name, "package_sha256":digest(got),
                "package_bytes":len(got), "burner_address":"0x0", "app_offset":"0x2000",
                "fill":"FF", "full_image_boot_and_burner_import":"NOT_TESTED"}
        with receipt.open("x", encoding="utf-8") as f:
            json.dump(info,f,indent=2); f.write("\n")
        print("M5BURNER_PACKAGE_PASS", dest, info["package_sha256"], len(got))
        print("Full image boot and Burner import NOT TESTED; no flash, no SD, no upload")
    finally:
        if owned_temp:
            temp.unlink(missing_ok=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--source",type=Path,default=DEFAULT)
    p.add_argument("--output-dir",type=Path,default=Path(r"F:\build\tmp"))
    a=p.parse_args()
    package(a.source,a.output_dir)

if __name__=="__main__":
    main()
