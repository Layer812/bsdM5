#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2027 Layer812 and contributors
"""Export a user-confirmed R12 flash-tested app; no build, device, SD or upload."""
import argparse
import hashlib
import json
import re
from pathlib import Path

PROFILE = "R12_PR03_NATIVE_MADCTL00_PR02_HW04_PR08_R9D5S_NATIVE_RW_DIRECT_STANDARD_HOSTED_LCD_AUTO"
PREFIX = "BSDM5_R12_PR03_NATIVE_MADCTL00_"
OFFSET = 0x2000
FLASH_SIZE = 16 * 1024 * 1024
PINS = {
    "profile": PROFILE,
    "source": "e14e591d56eece07658eb7f167569373ff30616e",
    "nuttx": "f8c036c3ecf611d91854e7ebee128dba2f627976",
    "apps": "18d85e1616eb1e9ef480ea11cc923a0d3d3fe1ca",
    "lcd": "AUTO_ST7121_ST7123",
    "lcd_orientation": "BOTH_NATIVE_MADCTL00_DIRECT_LANDSCAPE",
    "touch": "ST7123",
    "pyxel_snapshot": "94736044b3c36265908f063e652df9936f4c3c4f",
    "base_onefile_sha256": "1e290e58fc20ea410abdfebfea5bee28d1563e1d703595068902966f7388e77a",
    "r10_fix1_onefile_sha256": "752b60e0ee492617d0975d5fa05b510b4e944090a4b8c0bf944982f1b8ad4183",
    "orientation_patches": {
        "0004-bsd-pr03-native-lcd.patch": "b388752a836b0508e8f708de0dddac407fa8b9d3168bc6ca29c4c8a05d817a93",
        "0005-bsd-native-framebuffer.patch": "dccf28919ee41ea9334d133178ecc93e1cfd55334e184401314f1fb6dd10de36",
    },
    "st7121_post": "4b8b6d2a182d95598547dc71183fb3e38540006e",
    "bsd_fb_post": "b4c226e40abde0b52931f2a5186e0a3b51b1f4db",
    "pr02": ["c682807e0a1b7c7ccdb48305aaf32e8f4ad3cb1c",
             "4a1a17e580d72de5c6340ee680c9e656290829c5",
             "5ffd91fca07dfce6d1362e4f6d88678ffe790c17"],
    "pr08": {
        "01-esp-hosted-c6.patch": "b23f691e2eac912423d957edeb1ffff92e5c034307f4c86322d6bf87e96414fe",
        "02-tab5-hosted.patch": "6406287a538ea06be296e3244b158cb28359ff57a7584b037497d7ce2ef425f4",
    },
    "lcd_patches": {
        "pyxel-auto-1.patch": "04d65f942ffd2833669634c21bbd27a11fba224af95ef615574d095a12324b6d",
        "pyxel-auto-2.patch": "85de38045d1c462b796e0a650086feccbef50a743b70f5e5b0d2adb9e21061b6",
    },
    "hardware": "NOT_TESTED",
}

def need(ok, message):
    if not ok:
        raise RuntimeError(message)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def validate(run):
    match = re.fullmatch(PREFIX + r"(COM7|COM9)_\d{8}-\d{6}_[0-9a-f]{8}", run.name)
    need(match is not None, "Not an R12 run directory")
    port = match.group(1)
    out = run / "output"
    receipt = json.loads((out / "BUILD_PASS.json").read_text(encoding="utf-8"))
    for key, value in PINS.items():
        need(receipt.get(key) == value, "receipt mismatch: " + key)
    data = (out / "nuttx.bin").read_bytes()
    h = digest(data)
    need(65536 < len(data) <= 0x400000 and data[0] == 0xE9, "invalid app")
    need(receipt.get("image_sha256") == h and receipt.get("bytes") == len(data),
         "app does not match build receipt")
    cfg = set((out / "nuttx.config").read_text().splitlines())
    for key in ("PXSD_P4_NATIVE", "PXSD_P4_WRITE", "SDIO_DMA", "ESP32P4_TAB5_HOSTED",
                "WL_ESP_HOSTED_SDIO", "WL_ESP_HOSTED_C6_AUTO", "ESPRESSIF_SIMPLE_BOOT",
                "ESP32P4_TAB5_LCD_AUTO", "ESP32P4_TAB5_TOUCH_ST7123"):
        need("CONFIG_" + key + "=y" in cfg, "required config: " + key)
    for key in ("MMCSD_READONLY", "FS_FAT_READONLY", "MMCSD_SPI", "TAB5_C6_R3",
                "ESP32P4_TAB5_LCD_ST7121", "ESP32P4_TAB5_LCD_ST7123",
                "ESP32P4_TAB5_LCD_ILI9881C", "ESP32P4_TAB5_LCD_APO_TEST",
                "ESP32P4_TAB5_TOUCH_GT911", "ESP32P4_TAB5_LCD_NORMALIZE"):
        need("CONFIG_" + key + "=y" not in cfg, "unexpected config: " + key)
    log = (run / "BUILD_FLASH.log").read_text(encoding="utf-8", errors="replace")
    write = [line for line in log.splitlines() if line.startswith("+ ") and
             "write_flash 0x2000" in line and "--port " + port in line and
             run.name in line and "nuttx.bin" in line]
    need(len(write) == 1, "no unique logged APP-only flash")
    after = log.split(write[0], 1)[1]
    need("Hash of data verified" in after and
         re.search(r"Wrote " + str(len(data)) + r" bytes.*at 0x00002000", after),
         "flash size/address/hash verification missing")
    return port, data, h

def candidates(root):
    valid = []
    for run in sorted(root.glob(PREFIX + "*")):
        if not run.is_dir():
            continue
        try:
            port, data, h = validate(run)
            print("FLASH_LOG_MATCH", port, h, len(data), run)
            valid.append((run, port, h))
        except (RuntimeError, OSError, ValueError, KeyError) as exc:
            print("SKIP", run.name, str(exc))
    return valid

def write_package(run, output, full_flash):
    port, app, h = validate(run)
    output.mkdir(parents=True, exist_ok=True)
    stem = "bsdM5_R12_ST7121_ST7123_" + h[:12]
    files = {stem + "_APP_0x2000.bin": app}
    if full_flash:
        files[stem + "_16MB_M5Burner_0x0.bin"] = (
            b"\xff" * OFFSET + app + b"\xff" * (FLASH_SIZE - OFFSET - len(app)))
    manifest = {"profile": PROFILE, "app_sha256": h, "app_bytes": len(app),
                "source_port": port, "source_run": run.name,
                "evidence": "build receipt + flash log + operator selected confirmed run",
                "full_image_boot_and_burner_import": "NOT_TESTED",
                "packages": []}
    for name, data in files.items():
        manifest["packages"].append({"file": name, "sha256": digest(data),
                                      "bytes": len(data),
                                      "address": "0x0" if len(data) == FLASH_SIZE else "0x2000"})
    receipt = output / (stem + ".json")
    need(not receipt.exists() and not any((output / n).exists() for n in files),
         "output exists; no overwrite")
    for name, data in files.items():
        dest = output / name
        with dest.open("xb") as f:
            f.write(data)
        actual = dest.read_bytes()
        need(actual == data and (actual == app or
             actual[OFFSET:OFFSET+len(app)] == app), "package readback mismatch")
        print("PACKAGE_PASS", dest, digest(actual), len(actual))
    with receipt.open("x", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2)
        f.write("\n")
    print("IMPORT/BOOT OF PACKAGED FULL IMAGE NOT TESTED; NO FLASH / SD / UPLOAD")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, default=Path(r"F:\build\tmp"))
    p.add_argument("--list", action="store_true")
    sel = p.add_mutually_exclusive_group()
    sel.add_argument("--run", type=Path)
    sel.add_argument("--port", choices=["COM7", "COM9"])
    p.add_argument("--confirm-tested", action="store_true",
                   help="Select only a run you physically confirmed; flash logs alone do not prove boot")
    p.add_argument("--full-flash", action="store_true",
                   help="Also create 16MiB FF-padded image at 0x0; can erase other flash contents")
    p.add_argument("--output-dir", type=Path, default=Path(r"F:\build\release\bsdM5_R12"))
    a = p.parse_args()
    if a.list or (a.run is None and a.port is None):
        candidates(a.root)
        return
    need(a.confirm_tested, "Confirm the selected run was physically tested")
    if a.run:
        run = a.run
    else:
        found = [r for r, port, _ in candidates(a.root) if port == a.port]
        need(len(found) == 1, "select exact physically confirmed --run (zero or multiple candidates)")
        run = found[0]
    write_package(run, a.output_dir, a.full_flash)

if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, OSError, ValueError, KeyError) as exc:
        raise SystemExit("STOP: " + str(exc))
