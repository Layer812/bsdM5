# bsdM5 — 4.3BSD on M5Stack Tab5

M5Stack Tab5（ESP32-P4）で SIMH により MicroVAX II（KA630）をエミュレートし、4.3BSD Quasijarus を動かすプロジェクトです。Tab5 の液晶・キーボードを端末として利用し、ESP32-C6 経由の Wi-Fi から BSD ゲストの外向きネットワーク接続を行います。

**現在の公開範囲：R42 を基にしたアプリケーション／SIMH 移植ソースのプレビュー（2026-12-20）。** bsdM5 用に変更した NuttX 本体・Tab5 ボードサポートは Apache NuttX のコーディング規約に準拠するよう整備した後に公開予定です。上流の Apache NuttX 自体は既に公開されています。このリポジトリだけで実機用ファームウェアを完成・書き込みできる状態ではありません。

## 利用案内

- [使い方・ネット接続・SDカードとBSDディスクの準備（日本語／English）](docs/USER_GUIDE.md)
- [ソース構成・上流ソースの取得・開発引き継ぎ（日本語／English）](docs/SOURCE.md)
- [ライセンスと著作権](LICENSE.md) / [第三者クレジット](THIRD_PARTY_NOTICES.md)


### 開発引き継ぎ・公開判定（2026-12-20 追記）

- [開発共通規約・公開範囲（rule.txt）](rule.txt)
- [実装・検証・未解決事項と次工程（bsd.txt）](bsd.txt)
- [公開前チェックリスト](docs/RELEASE_CHECKLIST.md)

公開版にはSIMH由来の移植コードとbsdM5アプリケーションの実ファイルがありますが、NuttX本体のTab5移植差分、ゲストBSDディスクおよびROMは含まれません。

- [著作権監査・単独動作対応](docs/COPYRIGHT_AUDIT.md)

### 開発状況

- MicroVAX II の実命令エミュレーション、RQ/MSCP ディスク、XQ/DEQNA 相当のゲスト Ethernet。
- Tab5 液晶（横1280×720、VT100端末）、A164 キーボードと USB HID キーボード対応（USBの全キー実機確認は未完了）。
- 元ディスクを読み取り専用で開き、書き込みは揮発性 RAM-COW に保持。
- Wi-Fi SSID 選択、DHCP、ゲスト TAP/NAT44、BSD 設定マクロ。外部ネットワーク接続の実機確認歴がありますが、パケット損失の改善・再検証は継続中。
- 内部R42候補の現行Tab5実機では、FIX1でWi-Fi接続・USB非接続動作、FIX2でMACRO/Wi-Fiのタッチ反応の正常化をユーザーが確認しました（2026-12-21）。量産型Tab5の評価、全機能回帰試験、公開ソースからの完全ビルドは未完了です。

ファームウェアバイナリ、BSD ディスクイメージ、ROM データ、NuttX 本体の移植差分は同梱しません。

### USBシリアルモニタについて

単独動作向けの既定設定では bsdM5 タスクの標準入出力を `/dev/null` に切り替え、SIMH出力をLCD/UIに送ります。シリアルデバッグは `CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG=y` のときのみ有効です。現行Tab5のFIX1でUSB非接続動作をユーザーが確認しました。独立電源からの冷間起動の詳細・NuttXボード初期化とログ、量産型の評価は別途必要です。

## English

bsdM5 runs 4.3BSD Quasijarus on M5Stack Tab5 (ESP32-P4) using SIMH's MicroVAX II emulation. The local LCD and keyboards act as a terminal; outbound guest networking uses the ESP32-C6 Wi-Fi connection.

This is an R42-based **application and SIMH port source preview**, dated 2026-12-20. The bsdM5-specific NuttX core/board port will be published after it complies with Apache NuttX coding standards. Upstream Apache NuttX is already public. This repository is not yet a standalone firmware build or flash package.

The current Tab5 was user-tested for Wi-Fi and USB-disconnected operation on internal FIX1, and normal touch response on FIX2 (2026-12-21). These results do not qualify the public source preview or production-chip hardware for release. Wi-Fi credentials are not persisted by the application; see the MACRO command sequence in the user guide.

See the [user guide](docs/USER_GUIDE.md), [source and development guide](docs/SOURCE.md), [licensing](LICENSE.md), and [third-party notices](THIRD_PARTY_NOTICES.md). Disk images, ROMs, firmware binaries and the modified NuttX platform are not distributed here. Guest networking has worked in earlier hardware tests; USB keyboard coverage, network stability and R42 full hardware regression remain open.
