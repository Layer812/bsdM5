# ソース構成・開発 / Source and development

## 公開範囲

2027-01-02：R12の[実機結果](R12_VALIDATION.md)と[アプリ/SIMHソース差分](../validation/r12-native/README.md)を追加。LCDの上流提出は [apache/nuttx#24742](https://github.com/apache/nuttx/pull/24742)（Draft）。BSD固有のNuttX統合差分は引き続き公開保留です。

2026-12-30：R10 LCD AUTO FIX1 の[実機結果](R10_VALIDATION.md)・[アプリ/SIMHソース差分](../validation/r10-fix1/README.md)を追加しました。標準ESP-Hosted、SD直接RW、ST7121/ST7123対応の成功版です。公開済みR42正本とR9の記録は保持、NuttX本体の公開保留も維持します。

2026-12-29：R9 FIX5の[統合実機検証記録](PR02_PR08_VALIDATION.md)と[アプリケーション差分・固定ソース情報](../validation/r9-fix5/README.md)を追加しました。既存のR42公開版ソースはそのまま保持しています。R9は別の開発検証版で、NuttX本体の差分は規約準拠後に公開する方針を維持します。

R42 を基にした bsdM5 のアプリケーション／SIMH 移植ソースです。変更済みの SIMH コードは実際のソースファイルとして収録し、未変更の上流ソースは正確なコミットと Git blob ID で固定します。

| ディレクトリ | 内容 |
| --- | --- |
| `nuttx_bsd_singleuser/src/` | VAX実行、BSD起動、RQ0、RAM-COW、LCD/VT100、A164/USB HID、Wi-Fi UI、TAP接続、設定マクロ |
| `nuttx_bsd_singleuser/nuttx_app/` | NuttX アプリ側エントリ、CMake、Kconfig |
| `nuttx_bsd_singleuser/c6/` | C6 Hosted フレーム処理、スキャン/STA プロトコル、ボードとのインターフェイス |
| `nuttx_bsd_singleuser/tests/` | ホストで動くテストとフィクスチャ |
| `nuttx_bsd_singleuser/tools/` | PC上でのディスク準備 |
| `simh/native/` | VAX CPU、KA630、RQ/MSCP、XQ、時計、コンソール、デバイス構成の移植実装 |
| `simh/overlay/` | SIMHディスク、Ethernet、I/O等の差分適用済みソース |
| `simh/include/` | RISC-VとSIMHの名前空間衝突等の調整 |
| `simh/SOURCE_CLOSURE.json` | 47個の翻訳単位と上流依存ファイルの固定リスト |
| `simh/prepare_sources.py` | 固定されたソースをローカルで組み合わせる補助ツール |

## 上流 SIMH の用意

Open SIMH: https://github.com/open-simh/simh

固定コミット：`87eb7d5e96f9ce0ee6ac183e20160e5c486b0712`

```sh
git clone https://github.com/Layer812/bsdM5.git
git clone https://github.com/open-simh/simh.git
git -C simh checkout --detach 87eb7d5e96f9ce0ee6ac183e20160e5c486b0712
cd bsdM5
```

本リポジトリに含まれない ROM ヘッダー（VAX/vax_ka630_bin.h、PDP11/pdp11_xq_bootrom.h）についても、上流側の取得・利用条件を確認してください。必要なデータをローカル使用する権限がある場合のみ、次のコマンドを実行します。

```sh
python3 simh/prepare_sources.py --upstream ../simh --output ../bsdM5-simh-stage --with-rom-headers
```

ツールは上流 Git object とマニフェストを照合し、ソースと CMake のリストを新しいディレクトリに生成します。自動ダウンロード・コンパイル・フラッシュ書き込みは行いません。

## NuttX 本体の公開予定

Apache NuttX 上流：https://github.com/apache/nuttx  
NuttX Apps 上流：https://github.com/apache/nuttx-apps

bsdM5 向けに改修した NuttX 本体、Tab5 ボード／アーキテクチャ対応、PSRAM・SDMMC・C6 SDIO/ネットデバイス等の低レベル実装は、Apache NuttX のコーディング規約へ準拠させた後に公開予定です。NuttXアプリ側の CMake/Kconfig は本リポジトリにありますが、現状は統合の参照情報であり、単独では実機ファームウェアをビルドできません。公開時に再現可能なビルド手順を追加します。

その他の外部依存：TinyUSB、Espressif HAL、ESP-Hosted 等。権利と出典は [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) を参照。

## ファームウェアと対応状況

現状版ファームウェアは [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V) で公開しています。ESP32-P4 rev 1.3 の Tab5 で動作確認済みですが、rev 3.0 における動作は未確認です。このリポジトリだけでの完全な再現ビルドはまだできません。BSDディスク・ROM等の権利が独立するデータはソースと分離します。

## English

The source tree contains the R42-based application, adapted SIMH translation units, C6 protocol/UI, RAM-COW, terminal and keyboard code, source-staging metadata, and host tests. Unmodified SIMH source is referenced by a fixed upstream commit and Git blob IDs. The staging command above only assembles local source inputs; it requires authorisation for the externally obtained ROM headers, and is not a firmware build.

The bsdM5-specific NuttX core and Tab5 board/architecture port, including its low-level PSRAM, SD and C6 integration, will be published after bringing it into compliance with Apache NuttX coding standards. A full standalone build is therefore not yet possible from this repository. Reproducible build directions will follow with the platform source. The as-is firmware is available via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V). BSD shell, LCD, keyboard and external network operation have been demonstrated on revision 1.3 hardware; revision 3.0 remains unverified. A complete cross-build from this public source preview has not been demonstrated.

## Standalone console / 単独動作ビルド設定

Default: CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG=n, CONFIG_DEV_NULL=y. Start simhbsd in its own NuttX task group so dup2 does not change an unrelated shell or service. No USB serial input or per-character TX is required in this mode; LCD/UI and hardware input remain active. Debug builds opt in with SERIAL_DEBUG=y; serial logging may wait for the host. Operation without a PC serial monitor has been demonstrated on rev 1.3 hardware, including R10 FIX1 and R12 owner-confirmed startup; exhaustive startup and rev 3.0 testing remain unverified.

Host tests: `bash nuttx_bsd_singleuser/tests/r42/run_host.sh` (includes standalone-console tests), plus `python3 nuttx_bsd_singleuser/tests/test_prepare_new_sd.py`. See [copyright and provenance information](COPYRIGHT_AUDIT.md).
