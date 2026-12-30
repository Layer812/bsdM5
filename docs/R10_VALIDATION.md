# R10 LCD AUTO FIX1 — hardware validation / 実機確認
2026-12-30 JST

## Exact app image

| Field | Value |
|---|---|
| Profile | R10_PR02_HW04_PR08_R9D5S_NATIVE_RW_DIRECT_STANDARD_HOSTED_LCD_AUTO_FIX1 |
| App bytes | 1459296 |
| APP SHA-256 | `d16a65060a598aff2ac0c1ee10c2ee6e20fac396165bec40f0f6c6721d4508e2` |
| Simple Boot app address | `0x2000` |
| NuttX base | `f8c036c3ecf611d91854e7ebee128dba2f627976` |
| NuttX Apps base | `18d85e1616eb1e9ef480ea11cc923a0d3d3fe1ca` |

The owner's build log reports a valid image checksum and the app digest above. The same app was tested by the owner on two physical Tab5 units. These are owner reports; the full combined flash package has not yet been tested. PR02/PR08 are local work-item identifiers, not upstream PR numbers.

## Observations

| Test | Evidence / result |
|---|---|
| ST7121 LCD auto-selection and BSD boot | owner verified; initial 180-degree display inversion corrected in FIX1 |
| ST7121 display/touch after FIX1 | owner confirmed normal |
| ST7123 regression on same FIX1 app | owner confirmed normal operation plus Wi-Fi and SD writing |
| USB serial disconnected startup | owner confirmed startup without a serial connection on current FIX1 setup; separate cold boot on each variant not established |
| Persistence after reboot | owner confirmed in the preceding R10 integration test; not repeated separately for both FIX1 units |
| Host geometry regression | 2,764,800 checked pixel mappings, including dirty scanline ranges and padded stride |
| Host panel-ID model | ID 1 / 3, retry, unknown ID and I2C failure cases passed |

Both observed CPU revisions are v1.3. There is no claimed CPU rev 3.0 or ILI9881C test, sustained throughput benchmark, full-image installation, long-duration stress or sudden power-off durability qualification. Wi-Fi+SD testing was reported on ST7123; it was not separately documented on ST7121.

## Source details

PR02 commit IDs: `c682807e0a1b7c7ccdb48305aaf32e8f4ad3cb1c`, `4a1a17e580d72de5c6340ee680c9e656290829c5`, `5ffd91fca07dfce6d1362e4f6d88678ffe790c17`. PR08 R9D5S standard ESP-Hosted SDIO integration. Board LCD AUTO based on the prior pyxelM5 R2 implementation; ST7121 framebuffer transform corrected in the BSD app only, retaining ST7123 touch processing and partial updates. NuttX low-level source publication remains subject to coding-standard review.

[Application/SIMH overlay](../validation/r10-fix1/README.md) · [User guide](USER_GUIDE.md) · [Previous R9 evidence](PR02_PR08_VALIDATION.md).

## M5Burner package

The [local packaging tool](../tools/package_r10_m5burner.py) takes only the exact owner-tested app by above SHA-256. It places it at 0x2000 in a 16 MiB image filled with FF outside the app and reports the package hash. Burner flashing address for the *padded package* is 0x0 (not 0x2000). This full-flash form can replace other contents of the device flash; the raw app-only image should instead be written at 0x2000. No reads from a device, writes to microSD, automatic flash or upload are performed by the packaging tool. Owner must verify the full-image import/boot and applicable firmware-redistribution rights before public distribution. The previous WebBurner entry does not automatically change with this source commit.

## 日本語

両LCDの起動・表示・タッチ、ST7123でのWi-Fi/SD書き込み、USBシリアル未接続での起動が所有者報告で確認済みです。従来のR10で再起動後の保存データも確認されています。FIX1の両機種で個別に全機能を再試験したという意味ではありません。16MiB全フラッシュ用パッケージは未実機検証です。NuttX本体の公開保留、既存ライセンス、BSDディスク・独立ROMデータの非同梱方針は維持します。
