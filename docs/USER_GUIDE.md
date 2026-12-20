# 利用ガイド / User guide

公開ソースプレビュー R42 / 2026-12-20

**以下は対応ファームウェアの公開後に利用するための操作説明です。現在はファームウェア／NuttX 移植本体を同梱していません。書き込み手順ではありません。**

## 1. 必要なもの

- M5Stack Tab5（ESP32-P4、PSRAM 32 MB、microSD、ESP32-C6 Wi-Fi）。
- キーボード：A164 または対応 USB HID キーボード。USBの全キー組み合わせは未検証。
- FAT32 の microSD カードと、使用許諾を確認した 4.3BSD Quasijarus のディスク。
- ネット利用時はアクセスを許可された Wi-Fi アクセスポイント（2.4 GHz）とインターネット接続。Wi-Fi は必須ではありません。

## 2. BSD ディスクの準備

本リポジトリは BSD ゲストディスクを配布しません。4.3BSD Quasijarus のイメージの入手例として、以下を案内します。配布元の権利・利用条件を自分で確認し、使用可能な場合にのみ取得してください。掲載先のリポジトリに包括的なライセンス表記がないため、再配布可能とは判断していません。

- [4.3BSD Quasijarus プロジェクト](https://ifctfvax.superglobalmegacorp.com/)
- [ディスク取得元：narukeh/4.3BSD-Quasijarus の quasdisk.dsk.xz（固定コミット）](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz)

確認済みのイメージ：

| 項目 | 内容 |
| --- | --- |
| 配布ファイル名 | quasdisk.dsk.xz |
| 展開後の名前 | QUASDISK.DSK |
| 展開後サイズ | 622,932,480 バイト |
| 展開後 SHA-256 | `7b925c21dac0c166341b57a63d08c6ab564185d9d7af8b74443c35c63b5421db` |
| microSD上の配置 | ルート直下 `/QUASDISK.DSK` |

PC上で Python 3 を使う場合（先に使用可能なイメージを取得）：

```sh
python nuttx_bsd_singleuser/tools/prepare_new_sd.py --source quasdisk.dsk.xz --output-dir NEW_SD_FILES
```

展開とサイズ・SHA-256 照合が成功したら、生成された `NEW_SD_FILES/QUASDISK.DSK` のみを、既に FAT32 で準備したカードのルートに手動でコピーしてください。既存ファイルとの衝突を確認し、上書き・再フォーマットは安易に行わないでください。ツールは既存の出力を上書きしません。圧縮された .xz のままでは起動できません。

Tab5 側は元のディスクを読み取り専用で使用します。ゲスト内の変更は RAM-COW に保持され、再起動で消えます。重要なファイルの永続保存用途には未対応です。ROM は付属せず、別途許諾を確認した必要な ROM データを使う構成です。

## 3. 起動と端末

対応ファームウェアが導入済みの Tab5 を起動すると、液晶に SIMH/VAX/BSD の起動表示が出ます。BSD がシングルユーザーモードで起動し、シェルプロンプト `#` が表示されるまで待ちます。A164 または対応 USB HID キーボードで操作できます。液晶は横向き1280×720、80×28文字の端末です。

Wi-Fi は必要な場合だけ設定します。

## 4. Wi-Fi 接続と BSD 側ネットワーク設定

1. Tab5 右上の **Wi-Fi** をタップします。
2. **S: SCAN** でアクセスポイントを検索し、1〜8 の選択キーまたはタッチで SSID を選びます。SSID 手入力は **M: ENTER SSID**。
3. パスワード入力欄に入力して Enter。入力はマスクされます。オープンネットワークは空欄で確定します。入力中の Ctrl+C はキャンセルです。
4. 接続状態、Tab5 側の DHCP IPv4 アドレス、NAT 準備状態を確認します。
5. **Q: CLOSE** で端末へ戻ります。
6. BSD のシェル `#` が入力可能な状態で **MACRO** をタップし、**ENTER: RUN** で実行します。マクロ実行中は手入力を重ねないでください。パネルをタップすると中断できます。
7. オンライン時、マクロは /usr のマウント、ループバックと qe0、TERM=vt100、経路、DHCP由来DNS、疎通確認などを順に実施します（最大14ステップ）。オフライン・失敗時は手順が異なります。MACRO_COMPLETE はシェル手順終了を示すもので、外部接続の成功を保証しません。
8. 接続を切るときは Wi-Fi パネルの **D: DISCONNECT**。

構成：

```text
BSD (qe0: 10.88.0.2/24)
    | emulated XQ / TAP
Tab5 (gateway: 10.88.0.1/24, NAT44)
    | ESP32-C6 Wi-Fi / DHCP
Access point / Internet
```

BSD シェルでの確認例：

```sh
ifconfig qe0
netstat -rn
ping 10.88.0.1 56 3
ping 8.8.8.8 56 3
```

DNS と到達先が利用可能であれば、BSD の telnet クライアントで外部の許可されたホストへ接続できます（`telnet ホスト名 ポート番号`）。Telnet は平文通信です。個人情報・認証情報の入力には適しません。古い BSD が現代の HTTPS・SSH・暗号方式をそのまま利用できるとは限りません。

ゲストから外向きの NAT44 通信を想定しています。外部からの Telnet ログイン、ポート転送、inetd の自動公開は提供しません。Wi-Fi パスワードは本アプリの永続設定として保存しません。

## 5. 現時点の制約

- ネット接続の実機成功歴あり。ただし外部 ping のパケット損失が観測されており、全環境での安定動作は未確認。
- USB HID の認識は実機確認歴あり、記号および Shift を含む全キーの確認は未完了。
- PC 非依存の R42 統合状態は全機能回帰試験未完了。
- NuttX 本体・Tab5 ボード移植の公開と対応ファームウェアは今後の予定。
- ゲストのデータは揮発性。ディスクや ROM は配布対象外。

---

## English

These instructions describe the intended operation of a compatible firmware release. No flashable package or modified NuttX platform is supplied in this source preview.

### Hardware and disk

Use M5Stack Tab5, a supported A164 or USB HID keyboard, a FAT32 microSD card and an authorized 4.3BSD Quasijarus guest image. Wi-Fi is optional. USB keyboard coverage is not yet fully verified.

The [pinned external disk source](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) provides the reference compressed image. Check the rights and terms before obtaining it: the source repository has no blanket license declaration. It is not distributed by bsdM5. The decompressed reference is 622,932,480 bytes, SHA-256 `7b925c21dac0c166341b57a63d08c6ab564185d9d7af8b74443c35c63b5421db`.

Run the preparation command in section 2 on a PC; copy the verified QUASDISK.DSK manually to the root of an already prepared FAT32 card. The tool refuses to overwrite existing output. Do not use the compressed file on the SD card. The guest writes to volatile RAM-COW, not to the original image. Changes disappear on restart. ROMs are not supplied.

### Boot and network

Boot compatible firmware and wait for the single-user BSD shell's # prompt on the LCD. For networking:

1. Tap Wi-Fi in the upper-right corner; choose S: SCAN, select an SSID (1–8 or touch), or choose M: ENTER SSID.
2. Enter the masked password (empty for an open network), then Enter. Ctrl+C cancels an input field.
3. Check DHCP IPv4 and NAT readiness; Q: CLOSE returns to the terminal.
4. At the BSD shell prompt, tap MACRO, then ENTER: RUN. Wait for the shell steps (up to 14 when online) without typing over them. Touch the macro panel to cancel if necessary. The macro mounts /usr, configures loopback, qe0, TERM=vt100, gateway and DHCP-derived DNS, and checks connectivity. Completion is not proof that external connections work.
5. Use the diagnostic commands above. The guest is 10.88.0.2/24, gateway 10.88.0.1/24, with outbound NAT44 through C6 Wi-Fi. D: DISCONNECT disconnects.

Telnet to an authorized remote host is plaintext; do not send sensitive information. Modern TLS/SSH compatibility is not assured. No inbound port forwarding or automatic inetd exposure is provided. The application does not persist Wi-Fi passwords.

External connectivity has been demonstrated in earlier hardware tests, but packet loss and full R42 hardware regression remain open. The modified NuttX platform and firmware will be released separately.

## USBシリアル未接続 / Standalone operation

対応ファームウェアの既定設定はPCシリアルモニタを必要としない構成を目指します。LCD・A164/USBキーボードで操作する設計です。シリアルデバッグを有効化したビルドは別扱いです。現時点ではホスト試験のみ完了し、PC未接続の実機冷間起動およびNuttXボードログの非ブロッキング性は未確認です。
