# bsdM5 — 4.3BSD on M5Stack Tab5

[**M5Stack WebBurner**](https://burner.m5stack.com/8LSQ7V) · [User Guide / 利用ガイド](docs/USER_GUIDE.md)

## R10 LCD AUTO FIX1 — 2026-12-30

A single firmware supports both **ST7121 and ST7123** LCD variants of the M5Stack Tab5. On ESP32-P4 rev 1.3 hardware the owner confirmed both display variants, corrected touch/display alignment, BSD boot, and on ST7123 also Wi-Fi and SD writes. Startup without a PC USB serial connection was confirmed. The earlier R10 integration additionally confirmed persistence across reboot. R10 uses direct SD image writes, **not** the volatile RAM-COW of the R42 preview.

- [R10 validation and firmware status / 実機確認](docs/R10_VALIDATION.md)
- [R10 application and SIMH source overlay / ソース差分](validation/r10-fix1/README.md)
- [R9 FIX5 historical integration evidence](docs/PR02_PR08_VALIDATION.md)

**WebBurner status:** the link above is the existing distribution entry. R10 FIX1 has been qualified as an app-only image and is ready for the owner's M5Burner packaging/import check. This repository update does not itself replace that WebBurner firmware; check the version shown by Burner before use.

**2026-12-30 実機確認：** ST7121 / ST7123 を単一ファームウェアで自動識別し、両方の実機でBSD起動と表示・タッチを確認しました。ST7123でWi-FiとSD書き込みの共存を確認し、USBシリアル未接続でも起動することを確認しました。R10はSDイメージへ直接保存します。従来のR42はRAM-COW（再起動で消失）です。WebBurnerの更新状況はBurner上のバージョンを確認してください。

## English

I've released a port of 4.3BSD for the M5Stack Tab5 — for now, as-is.

I ported it to see how the NuttX drivers for the Tab5 behave in practice. Wi-Fi, native SD read/write and the two LCD variants are working. My tested Tab5 units both use ESP32-P4 revision 1.3; the LCD controller variation is independent of CPU silicon revision. I'd love to hear how it runs on your device. The Tab5 driver work is being prepared for contribution to Apache NuttX.

bsdM5 uses SIMH to emulate a MicroVAX II (KA630) running 4.3BSD Quasijarus. The Tab5 LCD and a physical keyboard serve as the terminal. Outbound guest networking uses ESP32-C6 Wi-Fi.

### Getting started

- Install the compatible version via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V).
- Prepare a FAT32 microSD card and authorized BSD disk image using the [user guide](docs/USER_GUIDE.md). **Back up the disk first: R10 writes to the original image.**
- Connect an A164 or supported USB HID keyboard. A PC serial monitor is optional.
- Use the Wi-Fi panel (WPA2, password not saved by the application) and MACRO to configure guest networking. Guest interface: `qe0`, host Wi-Fi interface: `wlan0`.

### BSD disk image

- Reference image: [narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) (pinned revision).
- Extract the XZ archive, rename the resulting file to `QUASDISK.DSK`, and place it in the root of a FAT32 microSD card.
- Decompressed reference size: 622,932,480 bytes. See the [disk preparation guide](docs/USER_GUIDE.md#2-bsd-ディスクの準備) for SHA-256 verification and the extraction tool. After R10 writes to it, its hash will change.

The guest disk is not included with bsdM5. Check the source's rights and terms before obtaining or using it. Rev 3.0 silicon, other display types, long-term stability and power-loss durability are not qualified.

## 日本語

4.3BSDのM5Stack Tab5移植版を現状版として公開しています。

NuttX向けのTab5ドライバの動作を確認するために移植したものです。Wi-Fi、SDの読み書き、ST7121とST7123の両LCDが動いています。確認したTab5はいずれもCPU rev 1.3で、LCDの違いとCPUリビジョンの違いは別です。お試しいただいて「動いたよ」と教えてもらえると嬉しいです。Tab5向けドライバはApache NuttXへの貢献に向けて準備しています。

bsdM5はSIMHでMicroVAX II（KA630）をエミュレートし、4.3BSD Quasijarusを動かします。

### 使い方

- [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V) から対応ファームウェアを導入します。
- [利用ガイド](docs/USER_GUIDE.md) に沿ってFAT32のmicroSDと利用許諾を確認したBSDディスクを用意します。**R10はディスクへ直接書き込むため、使用前にバックアップしてください。**
- A164または対応USB HIDキーボードを接続します。PCのシリアルモニターは不要です。
- Wi-Fi（WPA2、パスワードはアプリに保存しません）とMACROでネットワークを設定します。BSD側は `qe0`、NuttX側Wi-Fiは `wlan0` です。

### BSDディスクイメージの取得元

- [narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz)（固定コミット）。
- XZを展開して `QUASDISK.DSK` にリネームし、FAT32のmicroSDのルート直下へ配置します。
- 初期サイズは622,932,480バイトです。SHA-256の照合方法は[利用ガイド](docs/USER_GUIDE.md#2-bsd-ディスクの準備)を参照してください。R10で書き込んだ後のハッシュは変化します。

ゲストディスクは同梱しません。配布元の権利・利用条件を確認してください。CPU rev 3.0、その他のLCD、長時間安定性、電源断時の耐久性は未確認です。

## Source and licenses / ソースとライセンス

- [Source guide / ソース構成](docs/SOURCE.md)
- [License / ライセンス](LICENSE.md) · [Third-party notices / 第三者クレジット](THIRD_PARTY_NOTICES.md)

This repository provides the application and SIMH port source preview. The bsdM5-specific NuttX platform and board/architecture modifications will follow after alignment with Apache NuttX coding standards; the public source alone cannot produce the complete firmware yet. Guest disk images and separate ROM data are not distributed here.

NuttX本体のTab5向け改修はApache NuttXのコーディング規約に準拠させた後に公開予定です。この公開リポジトリのみでの完全なファームウェアビルドはまだできません。BSDディスクと独立したROMデータは同梱していません。

## Feedback / 動作報告

[GitHub Issues](https://github.com/Layer812/bsdM5/issues) — please include CPU revision, LCD controller, firmware version and observed behavior.

CPUリビジョン、LCDの型番、ファームウェアのバージョン、動作した機能や問題点をお知らせください。
