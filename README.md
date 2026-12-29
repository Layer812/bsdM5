# bsdM5 — 4.3BSD on M5Stack Tab5

[**Install with M5Stack WebBurner**](https://burner.m5stack.com/8LSQ7V) · [User Guide / 利用ガイド](docs/USER_GUIDE.md)

## 2026-12-29 — R9 FIX5 integration validation

**Native SDMMC read/write and SDIO Wi-Fi work together on a physical Tab5.** The BSD R9 FIX5 development build combines the PR02 R5.5 RC2 SDMMC candidate with the PR08 SDIO/C6 candidate and shared-host arbitration. The tester confirmed external ping replies and a matching file copy while Wi-Fi was active.

- [Hardware validation and source details / 実機検証記録](docs/PR02_PR08_VALIDATION.md)
- [R9 application source overlay / R9アプリ差分](validation/r9-fix5/README.md)

The WebBurner link above still targets the earlier R42 preview, not R9 FIX5. The R9 candidate is not a new binary release and the NuttX driver changes have not yet been merged upstream.

**2026-12-29 実機確認：** PR02の4bit SDMMC RWとPR08のSDIO Wi-Fiを共通ホスト制御で統合し、BSD上で通信中のファイル書き込み・照合を確認しました。R9 FIX5は検証用開発版です。既存WebBurner版（RAM-COW）とは異なります。

## English

I've released a port of 4.3BSD for the M5Stack Tab5 — for now, just as-is.

I ported it to see how the NuttX drivers for the Tab5 behave in practice. Wi-Fi and a number of other features are already working.

My Tab5 uses ESP32-P4 revision 1.3, so I'd like to confirm the port on revision 3.0 (production silicon) before contributing the Tab5 support back to Apache NuttX. If you try it and it runs on yours, I'd love to hear about it!

bsdM5 uses SIMH to emulate a MicroVAX II (KA630) running 4.3BSD Quasijarus. The Tab5's LCD and a physical keyboard serve as the terminal, and outbound guest networking uses the ESP32-C6 Wi-Fi connection.

### Getting started

- Install the preview firmware via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V).
- Prepare a FAT32 microSD card and an authorized BSD disk image using the [user guide](docs/USER_GUIDE.md).
- Connect an A164 or supported USB HID keyboard.
- Use the Wi-Fi panel and MACRO to configure guest networking. Wi-Fi credentials are not saved by the application.

### BSD disk image

- Reference image: [narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) (pinned revision).
- Extract the XZ archive, rename the resulting disk to `QUASDISK.DSK`, and place it in the root of a FAT32 microSD card.
- The decompressed reference image is 622,932,480 bytes. See the [disk preparation guide](docs/USER_GUIDE.md#2-bsd-ディスクの準備) for SHA-256 verification and an extraction tool.

The guest disk is not included with bsdM5. Check the source's rights and terms before obtaining or using it.

This is an experimental, as-is release. Revision 1.3 hardware has been tested; revision 3.0 compatibility, full USB keyboard coverage and network stability across different environments have not yet been verified. Guest disk changes in the earlier WebBurner preview use volatile RAM-COW and are lost on restart. The separate R9 FIX5 development build verified direct persistent writes.

## 日本語

4.3BSD の M5Stack Tab5 移植版を、とりあえず現状版で公開しました。

NuttX 向けの Tab5 ドライバの動作を確認するために移植したものです。Wi-Fi など、いろいろな機能が動いています。

手元の Tab5 は CPU リビジョン 1.3 なので、3.0（量産型）で動作を確認してから、Tab5 対応を Apache NuttX に還元しようと思っています。お試しいただいて「動いたよ」と教えてもらえると嬉しいです！

bsdM5 は SIMH により MicroVAX II（KA630）をエミュレートし、4.3BSD Quasijarus を動かすプロジェクトです。Tab5 の液晶と物理キーボードを端末として使用し、ESP32-C6 経由の Wi-Fi で BSD ゲストから外部ネットワークに接続できます。

### 使い方

- [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V) からファームウェアを導入します。
- [利用ガイド](docs/USER_GUIDE.md) に沿って、FAT32 の microSD カードと利用許諾を確認した BSD ディスクを用意します。
- A164 または対応 USB HID キーボードを接続します。
- Wi-Fi と MACRO でゲスト側のネットワークを設定します。Wi-Fi のパスワードはアプリケーションに保存しません。

### BSD ディスクイメージの取得元

- 参照イメージ：[narukeh/4.3BSD-Quasijarus — quasdisk.dsk.xz](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz)（固定コミット）。
- XZ ファイルを展開し、`QUASDISK.DSK` にリネームして FAT32 の microSD カードのルート直下に配置してください。
- 展開後のサイズは 622,932,480 バイトです。SHA-256 の照合方法と展開ツールは [ディスク準備ガイド](docs/USER_GUIDE.md#2-bsd-ディスクの準備) を参照してください。

bsdM5 にはゲストディスクを同梱していません。取得・利用前に配布元の権利および利用条件をご確認ください。

現状版は実験的な公開です。rev 1.3 の実機で動作を確認していますが、rev 3.0 の動作、USB キーボードの全キー、さまざまなネットワーク環境での安定性は未確認です。従来のWebBurner版ではゲストのディスク変更はRAM-COWに保持され、再起動で消えます。別のR9 FIX5開発版では直接保存を実機検証しました。

## Source and licenses / ソースとライセンス

- [利用ガイド・ディスクの準備・Wi-Fi・MACRO / User guide](docs/USER_GUIDE.md)
- [ソース構成と上流 SIMH / Source guide](docs/SOURCE.md)
- [License / ライセンス](LICENSE.md) · [Third-party notices / 第三者クレジット](THIRD_PARTY_NOTICES.md)

This GitHub repository provides the application and SIMH port source preview. Firmware is available separately through WebBurner. The bsdM5-specific NuttX platform and Tab5 board modifications will be published after alignment with Apache NuttX coding standards; a complete firmware build from this public repository alone is not yet possible. BSD disk images and ROM data are not distributed in this repository.

この GitHub リポジトリではアプリケーションと SIMH の移植ソースをプレビュー公開しています。ファームウェアは WebBurner から提供します。NuttX 本体の Tab5 向け改修は Apache NuttX のコーディング規約に準拠させた後に公開予定です。現時点ではこのリポジトリだけでファームウェアを完全にビルドすることはできません。BSD ディスクイメージと ROM データは本リポジトリに同梱しません。

## Feedback / 動作報告

Reports are welcome via [GitHub Issues](https://github.com/Layer812/bsdM5/issues), especially on ESP32-P4 rev 3.0 units. Please include the CPU revision, firmware version, and what worked (or did not work).

[GitHub Issues](https://github.com/Layer812/bsdM5/issues) で CPU リビジョン、ファームウェアのバージョン、動作した機能や問題点を教えていただけると助かります。特に rev 3.0 の動作報告を歓迎します。
