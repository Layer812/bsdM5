# R12 — native MADCTL 0x00

Recorded 2027-01-02 from the owner's physical test reports.

| Test | ST7121 | ST7123 |
| --- | --- | --- |
| BSD display and correct orientation | Owner confirmed | Owner confirmed |
| Touch alignment | Owner confirmed | Owner confirmed |
| No horizontal artifacts | Owner confirmed | Owner confirmed |
| Starts without USB serial monitor | Owner confirmed | Owner confirmed |

Both units use ESP32-P4 rev 1.3. These are R12 owner observations; the separate
PR03 standalone AUTO and manual selection tests are not R12 firmware tests.
The earlier R10 integrated firmware demonstrated Wi-Fi and SD write/persistence.
R12 retains the same PR02 HW04 + PR08 R9D5S direct SD RW and ESP-Hosted
integration, but the reported R12 tests did not independently requalify
Wi-Fi throughput, SD write/persistence, or power-loss durability. The older
ILI9881C/GT911 combination and rev 3.0 are not qualified.

The native display configuration is MADCTL 0x00 on both panels. ST7121:
900 Mbps, 70 MHz DPI, continuous HS clock and no frame ACK. ST7123:
1000 Mbps, 70 MHz DPI. Attempts with reverse scan direction on ST7121
produced colored horizontal artifacts; this is an observation of the tested
configuration, not proof of an inherent panel defect. Optional rotation
belongs to applications; the driver adds no CPU/PPA rotation copy.
Reference: [98TAB5 by mochimochi-man](https://github.com/mochimochi-man/98TAB5).
Upstream LCD proposal: [apache/nuttx#24742](https://github.com/apache/nuttx/pull/24742)
(Draft; not merged).

## Source and firmware identity

The application overlay is recorded in [validation/r12-native](../validation/r12-native/README.md).
The exact R12 terminal postimage is pinned. The public overlay was applied
successfully to the public source preimages; that is a source verification,
not a new target build. The archived R12 launcher self-test verified its
embedded payload. The original ROM bytes and exact run SHA-256 are on the
owner's build PC; no ROM file is claimed to be available here.

## M5Burner packaging

The [local packaging script](../tools/package_r12_m5burner.py) checks the
R12 build receipt, source/config pins, image length/SHA-256 and corresponding
APP-only flash log. These checks are not proof of a successful BSD boot:
the owner must select the exact physically confirmed run.
No rebuild, device access, SD writes or automatic upload.

Example (Windows, from repository root):

```powershell
C:\Python314\python.exe tools\package_r12_m5burner.py --list
C:\Python314\python.exe tools\package_r12_m5burner.py --port COM7 --confirm-tested --full-flash
```

Use the second command only if the unique validated COM7 run is the
physically confirmed one. If multiple candidates appear, select the exact
confirmed run explicitly using `--run "F:\build\tmp\<actual run directory>"`
instead of `--port COM7`. COM9 works likewise. The script writes a raw
APP-only copy at address **0x2000**, and with `--full-flash` also a 16 MiB
FF-padded M5Burner image at address **0x0**, with a JSON checksum receipt.
Do not use 0x2000 for the padded image. The padded image can replace other
flash contents and has not been tested for import or boot. Do not select
"erase all" when using APP-only. Confirm redistribution rights for firmware
including embedded third-party ROM data before public upload. The existing
[WebBurner entry](https://burner.m5stack.com/8LSQ7V) is not changed by this
repository update.

## 日本語

両LCDのBSD表示・タッチ・横線なし・シリアル未接続起動を所有者報告で確認。
SD直接RW・Wi-FiはR10の構成を維持しますが、R12での個別再試験とは区別します。
BSDディスクは直接更新されるためバックアップし、電源を切る前にBSDで
`sync`、`halt`を実行してください。ROMは実機成功時のローカル出力からのみ
包装し、M5Burnerへのインポートと全フラッシュ版の実機確認は別途必要です。
