# Third-party notices / 著作権・第三者クレジット

| Component | Source / credit | Applicable information |
| --- | --- | --- |
| Open SIMH / VAX / PDP-11 device emulation | [Open SIMH](https://github.com/open-simh/simh/tree/87eb7d5e96f9ce0ee6ac183e20160e5c486b0712); Robert M. Supnik, Matt Burke, David T. Hittner and other contributors identified in the source files | [SIMH license](LICENSES/SIMH.txt), [upstream license information](https://opensimh.org/simh_license/). Existing per-file notices retained. |
| 4.3BSD | The Regents of the University of California and other original contributors | Guest operating system and programs are not distributed here; their individual notices/terms apply. |
| 4.3BSD Quasijarus | [Quasijarus Project / Michael Sokolov and contributors](https://ifctfvax.superglobalmegacorp.com/) | Guest distribution not included. |
| Reference disk | [narukeh/4.3BSD-Quasijarus, fixed disk reference](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) | No blanket license declaration was found for that repository. This is a provenance reference, not a grant of permission or redistributable package. |
| Apache NuttX and NuttX Apps | [Apache NuttX](https://github.com/apache/nuttx), [NuttX Apps](https://github.com/apache/nuttx-apps) | [Apache NuttX licensing](https://nuttx.apache.org/docs/latest/introduction/licensing.html), Apache License 2.0 with applicable third-party notices. Not bundled. bsdM5 board/core modifications will follow after coding-standard compliance. |
| TinyUSB | [TinyUSB contributors](https://github.com/hathach/tinyusb) | [MIT license](https://github.com/hathach/tinyusb/blob/master/LICENSE). External dependency, not bundled. |
| Espressif HAL / ESP-Hosted | [esp-hal-3rdparty](https://github.com/espressif/esp-hal-3rdparty), [ESP-Hosted](https://github.com/espressif/esp-hosted) | External platform/dependency; consult each upstream file's license and notices. |
| 8×8 bitmap font | Daniel Hepper, Marcel Sondaar, IBM, as credited in `bsd_lcd_font8x8.h` | Original source declares public-domain provenance; retained attribution. |

SIMH needs firmware headers for KA630 and DEQNA/XQ in the upstream reference. They are not included in this repository. Their own rights and terms must be checked separately; no redistribution permission for firmware or ROM data is presumed.

M5Stack, Tab5, Espressif, ESP32, MicroVAX, VAX, BSD, UNIX and other names are used to identify hardware, software and historical technologies. Ownership of trademarks remains with their respective holders. This independent project does not claim official endorsement.

日本語：上記は原著作者と依存ソフトの出典です。ソース中の原著作者表記は消さず、各ソフトウェアの条件を維持します。BSDディスク、ROM及び外部パッケージの権利は別途確認が必要であり、このリポジトリでは配布・再許諾していません。商標は各権利者に帰属します。

Project-original notices use Layer812 and contributors. The file-specific audit and unresolved historical origins are in [docs/COPYRIGHT_AUDIT.md](docs/COPYRIGHT_AUDIT.md). New original direct contributions to Apache NuttX are planned under Apache-2.0 with the upstream header; this does not change any existing third-party license.

R10 FIX1: The new application bridge and packaging script are MIT-marked (Layer812 and contributors). LCD AUTO derives from the earlier Apache-2.0 NuttX board work maintained in pyxelM5; upstream NuttX attribution remains intact. The low-level board patches are not included in this public overlay. The compiled firmware is distinct from the separate guest disk; confirm the redistribution terms for any embedded ROM headers and other third-party data before publishing the full image.

R12: Native LCD application changes retain MIT attribution (Layer812 and contributors). ST7121 settings are referenced from [98TAB5 by mochimochi-man](https://github.com/mochimochi-man/98TAB5), and vendor initialization is from Espressif. The separately submitted upstream board changes are in [Draft PR #24742](https://github.com/apache/nuttx/pull/24742). The BSD-specific platform integration remains unpublished. Firmware redistribution rights, including any embedded ROM headers, must be confirmed before distributing the binary.
