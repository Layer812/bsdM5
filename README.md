# bsdM5 — 4.3BSD on M5Stack Tab5

[**M5Stack WebBurner**](https://burner.m5stack.com/8LSQ7V) · [User Guide / 利用ガイド](docs/USER_GUIDE.md)

## R12 — Native LCD scanout (2027-01-02)

A single firmware supports ST7121 and ST7123. Both panels use native MADCTL 0x00; the application draws directly in the corresponding framebuffer coordinates. No CPU or PPA rotation copy is introduced. The owner confirmed display, touch, absence of horizontal artifacts and startup without a USB serial monitor on both ESP32-P4 rev 1.3 units.

- [R12 validation and release status](docs/R12_VALIDATION.md)
- [R12 application/SIMH source overlay](validation/r12-native/README.md)
- [Apache NuttX LCD contribution (Draft PR #24742)](https://github.com/apache/nuttx/pull/24742)
- [R10 integration evidence](docs/R10_VALIDATION.md) — SD direct writes, persistence and Wi-Fi were verified in the earlier integration; R12 retains these paths, but they were not separately requalified in the reported R12 display test.

**WebBurner:** the existing distribution link above is unchanged. R12 is a source update; the owner must package the exact tested local image and verify Burner import before replacing the existing firmware. No guest disk or separate ROM data is distributed here.

**日本語：** R12は両LCDをMADCTL 0x00のネイティブ方向に統一し、CPU/PPAでの反転コピーを追加しません。両実機で表示・タッチ・横線なし・USBシリアル未接続起動を確認済みです。SD直接RW・Wi-Fiは以前のR10で確認した構成を維持しますが、R12で個別に再試験したとは扱いません。WebBurnerの配布版は別途更新が必要です。

## English

I've released a port of 4.3BSD for the M5Stack Tab5 — for now, as-is.

I ported it to see how the NuttX drivers for the Tab5 behave in practice. Wi-Fi, native SD read/write and the two LCD variants are working. My tested Tab5 units both use ESP32-P4 revision 1.3; the LCD controller variation is independent of CPU silicon revision. I'd love to hear how it runs on your device. The LCD driver contribution is in [Draft PR #24742](https://github.com/apache/nuttx/pull/24742); other Tab5 contributions remain separate.

bsdM5 uses SIMH to emulate a MicroVAX II (KA630) running 4.3BSD Quasijarus. The Tab5 LCD and a physical keyboard serve as the terminal. Outbound guest networking uses ESP32-C6 Wi-Fi.

### Getting started

- Install the compatible version via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V).
- Prepare a FAT32 microSD card and authorized BSD disk image using the [user guide](docs/USER_GUIDE.md). **Back up the disk first: R10/R12 write to the original image.**
- Connect an A164 or supported USB HID keyboard. A PC serial monitor is optional.
- Use the Wi-Fi panel (WPA2, password not saved by the application) and MACRO to configure guest networking. Guest interface: `qe0`, host Wi-Fi interface: `wlan0`.

### BSD disk image

- Reference image: [narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) (pinned revision).
- Extract the XZ archive, rename the resulting file to `QUASDISK.DSK`, and place it in the root of a FAT32 microSD card.
- Decompressed reference size: 622,932,480 bytes. See the [disk preparation guide](docs/USER_GUIDE.md#2-bsd-ディスクの準備) for SHA-256 verification and the extraction tool. After R10/R12 write to it, its hash will change.

The guest disk is not included with bsdM5. Check the source's rights and terms before obtaining or using it. Rev 3.0 silicon, other display types, long-term stability and power-loss durability are not qualified.

## 日本語

4.3BSDのM5Stack Tab5移植版を現状版として公開しています。

NuttX向けのTab5ドライバの動作を確認するために移植したものです。Wi-Fi、SDの読み書き、ST7121とST7123の両LCDが動いています。確認したTab5はいずれもCPU rev 1.3で、LCDの違いとCPUリビジョンの違いは別です。お試しいただいて「動いたよ」と教えてもらえると嬉しいです。LCDドライバはApache NuttXへ[Draft PR #24742](https://github.com/apache/nuttx/pull/24742)として提出しました。その他の機能は独立して進めています。

bsdM5はSIMHでMicroVAX II（KA630）をエミュレートし、4.3BSD Quasijarusを動かします。

### 使い方

- [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V) から対応ファームウェアを導入します。
- [利用ガイド](docs/USER_GUIDE.md) に沿ってFAT32のmicroSDと利用許諾を確認したBSDディスクを用意します。**R10/R12はディスクへ直接書き込むため、使用前にバックアップしてください。**
- A164または対応USB HIDキーボードを接続します。PCのシリアルモニターは不要です。
- Wi-Fi（WPA2、パスワードはアプリに保存しません）とMACROでネットワークを設定します。BSD側は `qe0`、NuttX側Wi-Fiは `wlan0` です。

### BSDディスクイメージの取得元

- [narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz)（固定コミット）。
- XZを展開して `QUASDISK.DSK` にリネームし、FAT32のmicroSDのルート直下へ配置します。
- 初期サイズは622,932,480バイトです。SHA-256の照合方法は[利用ガイド](docs/USER_GUIDE.md#2-bsd-ディスクの準備)を参照してください。R10/R12で書き込んだ後のハッシュは変化します。

ゲストディスクは同梱しません。配布元の権利・利用条件を確認してください。CPU rev 3.0、その他のLCD、長時間安定性、電源断時の耐久性は未確認です。

## Source and licenses / ソースとライセンス

- [Source guide / ソース構成](docs/SOURCE.md)
- [License / ライセンス](LICENSE.md) · [Third-party notices / 第三者クレジット](THIRD_PARTY_NOTICES.md)

This repository provides the application and SIMH port source preview. The bsdM5-specific NuttX platform and board/architecture modifications will follow after alignment with Apache NuttX coding standards; the public source alone cannot produce the complete firmware yet. Guest disk images and separate ROM data are not distributed here.

NuttX本体のTab5向け改修はApache NuttXのコーディング規約に準拠させた後に公開予定です。この公開リポジトリのみでの完全なファームウェアビルドはまだできません。BSDディスクと独立したROMデータは同梱していません。

## Feedback / 動作報告

[GitHub Issues](https://github.com/Layer812/bsdM5/issues) — please include CPU revision, LCD controller, firmware version and observed behavior.

CPUリビジョン、LCDの型番、ファームウェアのバージョン、動作した機能や問題点をお知らせください。
