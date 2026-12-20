# ソース構成・開発 / Source and development

## 公開範囲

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

## 現状と今後

- 過去の実機では BSD シェル・LCD・キーボード・Wi-Fi を個別確認。外部ネット疎通も確認歴あり。
- 公開用ソースの C6 プロトコル、VT100 パーサー、設定マクロのホストテストを実施。
- 未確認：公開用ソース全体のクロスビルド、R42 の全機能実機回帰、ROMを含む実環境での公開用ソース生成ツールの統合試験。
- 次工程：NuttX コーディング規約準拠、Tab5ボード実装の公開、再現ビルド、実機テスト（USBキー、ネット損失、操作・起動安定性）、ファームウェアと正式手順の公開。
- 今後も BSDディスク・ROM等の権利が独立するデータはソースと分離します。

## English

The source tree contains the R42-based application, adapted SIMH translation units, C6 protocol/UI, RAM-COW, terminal and keyboard code, source-staging metadata, and host tests. Unmodified SIMH source is referenced by a fixed upstream commit and Git blob IDs. The staging command above only assembles local source inputs; it requires authorisation for the externally obtained ROM headers, and is not a firmware build.

The bsdM5-specific NuttX core and Tab5 board/architecture port, including its low-level PSRAM, SD and C6 integration, will be published after bringing it into compliance with Apache NuttX coding standards. A full standalone build is therefore not yet possible from this repository. Reproducible build directions and firmware will follow. Earlier hardware tests demonstrated BSD shell, LCD, keyboard and external network operation; full R42 hardware regression, keyboard coverage and network loss remain to be tested and improved. The source preview's host protocol, terminal and macro tests have been run, but not a complete cross-build.

## Standalone console / 単独動作ビルド設定

Default: CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG=n, CONFIG_DEV_NULL=y. Start simhbsd in its own NuttX task group so dup2 does not change an unrelated shell or service. No USB serial input or per-character TX is required in this mode; LCD/UI and hardware input remain active. Debug builds opt in with SERIAL_DEBUG=y; serial logging may wait for the host. The NuttX board port still needs validation of /dev/null registration, low-level USB/logging and startup scheduling without a cable. Host tests only; no target build or hardware result yet.

Host tests: `bash nuttx_bsd_singleuser/tests/r42/run_host.sh` (includes new standalone-console tests), plus `python3 nuttx_bsd_singleuser/tests/test_prepare_new_sd.py`. See bsd.txt and docs/COPYRIGHT_AUDIT.md.
