# 利用ガイド / User guide

> このガイドは公開中のR42 WebBurnerプレビューを対象とします。R9 FIX5開発版ではSDイメージへの直接書き込みとWi-Fi共存を実機確認済みです。[実機検証記録](PR02_PR08_VALIDATION.md)。R9 FIX5のファームウェアは未公開です。


現状版 / As-is preview

**ファームウェアは [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V) から導入できます。** 以下は導入後の操作説明です。この GitHub リポジトリにはファームウェアバイナリや改修済み NuttX 本体を同梱していません。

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

## 4. Wi-Fi 接続（Tab5側）

Wi-Fi は任意です。起動時に自動接続しないため、オフラインでもBSD端末として使用できます。

1. 液晶右上の **Wi-Fi** をタップします。
2. **S: SCAN** をタップ、または物理キーボードの S を押し、周囲の2.4 GHzアクセスポイントを検索します。表示される最大8件から数字キー（1〜8）または行をタップして選択します。SSIDが非表示または一覧にないときは **M: ENTER SSID** で手入力します。
3. 物理キーボードでパスワードを入力し Enter。入力はアスタリスクでマスクされます。8〜63文字の印字可能ASCIIを入力できます。オープンネットワークの場合は空欄でEnter。SSID手入力は1〜32バイトの印字可能ASCIIです。Backspaceで訂正、Ctrl+Cで入力をキャンセルします。
4. 接続・DHCP完了まで待ちます。接続後のWi-FiパネルにはTab5側のIPv4アドレス、ゲートウェイ、DNSが表示されます。接続状態の表示が緑になっても、BSDからのインターネット接続はまだ確認されていません。NATが準備できた状態で次のMACROを実行します。
5. **Q: CLOSE** または右上のWi-Fiボタンを再タップしBSD端末へ戻ります。
6. 切断するにはWi-Fiパネルの **D: DISCONNECT**。再接続時はSSIDを指定してパスワードを再入力してください。切断・再接続後は新しいDHCP/DNS情報を反映するためMACROを再実行します。

### パスワードを保存しない仕様

- bsdM5はSSID・パスワードを永続設定として保存しません。起動時の自動接続も行いません。
- パスワードはLCD上でマスクされ、アプリの一時入力バッファは接続要求の引き渡し時に、ワーカー側の一時資格情報は処理後に消去されます。パスワードをログへ出力しない設計です。
- 電源OFF・再起動後、または切断後の新規接続には再入力が必要です。ゲストBSDのディスクにWi-Fiパスワードを書く必要はありません。
- これはアプリの設計上の非保存方針です。C6側を含めた物理的な残留データの消去保証ではありません。

## 5. MACRO — BSD側の初期化とネットワーク設定

Wi-Fiボタンは **Tab5（NuttX）側** の接続設定、MACROは **ゲスト4.3BSD側** のシェル設定です。Wi-Fiへ接続しただけではBSDのIPアドレスや経路、DNSは設定されません。MACROは毎回の手作業を省くための固定コマンド列です。Wi-Fiなしでも /usr や端末、ローカルネットワークの準備に使えます。

BSDのrootシェル `#` が入力可能な状態で右上の **MACRO** をタップし、**ENTER: RUN** を選択します。メニューの Q は閉じるだけです。実行中は物理キーボードで別のコマンドを打たないでください。途中で止めるには上部の **MACRO** ボタンをタップするか Ctrl+C。通常のキー入力も実行を中断します（Enterを除く）。中断しても完了済みの設定はそのままです。

### 実行内容（オンライン時、最大14段階）

| 順序 | BSDシェルへ送るコマンド | 用途 |
| --- | --- | --- |
| 1 | `ifconfig lo0 inet 127.0.0.1 up` | ループバックを有効にする |
| 2 | `ifconfig qe0 inet 10.88.0.2 netmask 255.255.255.0 up` | ゲストの仮想Ethernetを設定 |
| 3 | `PATH=/etc:/bin:/usr/bin:/usr/ucb; export PATH; TERM=vt100; export TERM` | コマンド検索先と端末種別を設定 |
| 4 | `[ -f /usr/ucb/netstat ] || [ -f /usr/bin/netstat ] || /etc/mount /usr` | 必要に応じて /usr をマウント |
| 5 | `echo nameserver <DHCPで取得したDNSのIPv4アドレス> > /etc/resolv.conf` | 有効なDNSが取得できた場合にゲストのDNSを設定 |
| 6 | `route add default 10.88.0.1 1; netstat -rn \| grep '^default ' \| grep '10[.]88[.]0[.]1 '` | デフォルト経路を追加し確認 |
| 7 | `mount` | マウント状態を表示 |
| 8 | `ifconfig qe0` | ゲストIP・インターフェースを表示 |
| 9 | `netstat -rn` | 経路表を表示 |
| 10 | `ping 127.0.0.1 56 3` | 自分のループバックを確認 |
| 11 | `ping 10.88.0.1 56 3` | Tab5の仮想ゲートウェイを確認 |
| 12 | `ping 8.8.8.8 56 3` | 外部IPv4への疎通確認 |
| 13 | `ping google.com 56 3` | DNS名前解決と外部疎通を確認 |
| 14 | `netstat -in` | インターフェース・パケット統計を表示 |

Wi-Fi/NATが未準備の場合は5、6、12、13を省いた10段階です。オンラインでもDNS情報がなければ5、13を省略します。ゲートウェイから応答が得られない場合は13をスキップします。表の手順番号はオンライン時の最大構成です。実際のマクロは各手順の完了確認用のechoを付加し、シェル終了値が非ゼロの場合は停止します。古いBSDのpingでは応答がなくても終了値0となることがあるため、表示された受信数と損失率も確認してください。

MACROはfsck、swap、inetd起動、外部からのTelnet受付を行いません。/etc/resolv.confの変更を含むディスク書込みはRAM-COWに保持され、再起動で消えます。元のmicroSDディスクを変更しません。

### ネットワーク構成と確認

```text
BSD (qe0: 10.88.0.2/24)
    | emulated XQ / TAP
Tab5 (gateway: 10.88.0.1/24, NAT44)
    | ESP32-C6 Wi-Fi / DHCP
Access point / Internet
```

MACRO完了はインターネット接続成功を保証しません。BSDシェルでの確認例：

```sh
ifconfig qe0
netstat -rn
ping 10.88.0.1 56 3
ping 8.8.8.8 56 3
```

Wi-Fi接続不能時はSSID、パスワード、2.4 GHzアクセスポイント、DHCPを確認します。Wi-Fi側のサブネットがBSDの固定リンク（10.88.0.0/24）と重なる場合は接続設定を拒否するため、重ならないネットワークを使用します。

DNSと接続先が利用できれば、BSDのtelnetクライアントから外部の許可されたホストへ接続できます（`telnet ホスト名 ポート番号`）。Telnetは平文通信です。個人情報・認証情報の入力には適しません。古いBSDが現代のHTTPS・SSH・暗号方式をそのまま利用できるとは限りません。外向きNAT44のみで、外部からのログイン、ポート転送、inetdの自動公開は提供しません。

## 6. 現時点の制約

- ネット接続の実機成功歴あり。ただし外部 ping のパケット損失が観測されており、全環境での安定動作は未確認。
- USB HID の認識は実機確認歴あり、記号および Shift を含む全キーの確認は未完了。
- ESP32-P4 rev 1.3 の Tab5 で起動、Wi-Fi、USBシリアル非接続時の動作、タッチ操作を確認しています。rev 3.0（量産型）は未確認です。
- NuttX 本体・Tab5 ボード移植のソースはコーディング規約に準拠させた後に公開予定です。ファームウェアは WebBurner で公開しています。
- ゲストのデータは揮発性。ディスクや ROM は配布対象外。

---

## English

Install the as-is preview firmware via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V). These instructions cover operation after installation. This GitHub source preview does not include the firmware binary or modified NuttX platform.

### Hardware and disk

Use M5Stack Tab5, a supported A164 or USB HID keyboard, a FAT32 microSD card and an authorized 4.3BSD Quasijarus guest image. Wi-Fi is optional. USB keyboard coverage is not yet fully verified.

The [pinned external disk source](https://github.com/narukeh/4.3BSD-Quasijarus/blob/1e1785f1933c5393890301eb354250a05c155b3f/quasdisk.dsk.xz) provides the reference compressed image. Check the rights and terms before obtaining it: the source repository has no blanket license declaration. It is not distributed by bsdM5. The decompressed reference is 622,932,480 bytes, SHA-256 `7b925c21dac0c166341b57a63d08c6ab564185d9d7af8b74443c35c63b5421db`.

Run the preparation command in section 2 on a PC; copy the verified QUASDISK.DSK manually to the root of an already prepared FAT32 card. The tool refuses to overwrite existing output. Do not use the compressed file on the SD card. The guest writes to volatile RAM-COW, not to the original image. Changes disappear on restart. ROMs are not supplied.

### Boot and Wi-Fi (Tab5 host)

Boot compatible firmware and wait for the single-user BSD root shell's `#` prompt on the LCD. Wi-Fi is optional and does not connect automatically at startup.

1. Tap Wi-Fi at the upper right; choose S: SCAN. Select one of up to eight 2.4 GHz access points by number or touch, or choose M: ENTER SSID for a hidden or unlisted network. Manual SSID input supports 1–32 printable ASCII bytes.
2. Enter the masked password on the physical keyboard (8–63 printable ASCII characters, or empty for an open network), then Enter. Backspace edits; Ctrl+C cancels an input field.
3. Wait for DHCP; check the Tab5 IPv4 address, gateway, DNS and NAT readiness. A green Wi-Fi indicator does not by itself establish guest Internet connectivity.
4. Q: CLOSE or tap Wi-Fi again to return to the terminal. D: DISCONNECT disconnects. Re-enter the credentials for a new connection, and rerun MACRO after reconnecting to apply the new DHCP/DNS information.

The application does not persist Wi-Fi SSIDs or passwords; the password is masked, is not intentionally logged, and temporary application credential buffers are cleared after handing off and processing the connection request. Enter credentials again after reboot or disconnect. No password belongs in BSD's guest disk. This is the application's non-persistence policy, not a forensic guarantee of erasure throughout the C6 firmware.

### MACRO (guest BSD setup)

Wi-Fi connects the NuttX host; MACRO initializes the separate BSD guest. At the BSD root shell's `#` prompt, tap MACRO, then ENTER: RUN. Do not type over the running macro. Tap the top MACRO button or press Ctrl+C to cancel; other physical keys except Enter also interrupt the macro. Completed steps are not rolled back.

The exact command sequence is shown in section 5 (up to 14 steps): enable loopback and qe0, set PATH and TERM=vt100, mount /usr if required, configure DHCP-derived DNS and default route (when available), list mounts/interfaces/routes, ping loopback, gateway, external IPv4 and a DNS hostname, then show packet statistics. Offline mode runs ten steps without DNS, default route or external probes. Online without DNS skips the two DNS steps; DNS probing is skipped when no gateway reply is observed. The macro stops on nonzero shell status; successful completion alone is not proof of connectivity — check received packets and packet loss. It does not run fsck, swap, or enable inbound services. Guest changes, including resolv.conf, are volatile RAM-COW.

The guest is 10.88.0.2/24 and the Tab5 TAP gateway is 10.88.0.1/24. Avoid overlapping Wi-Fi subnets. Outbound NAT44 only; no inbound port forwarding or automatic inetd exposure. Telnet to an authorized remote host is plaintext; do not send sensitive information. Modern TLS/SSH compatibility is not assured.

External connectivity, USB-serial-disconnected operation and normal touch response have been demonstrated on ESP32-P4 rev 1.3 Tab5 hardware. Network stability across different environments and revision 3.0 production silicon compatibility remain unverified. The firmware is available on WebBurner; the modified NuttX platform is not distributed in this repository.

## USBシリアル未接続 / Standalone operation

通常の操作にPCのUSBシリアルモニタは不要です。LCDとA164/対応USBキーボードを使用します。rev 1.3 の Tab5 で USBシリアル未接続の動作を確認していますが、すべての電源条件および rev 3.0 での動作は未確認です。

A PC serial monitor is not required for normal use. Use the LCD and a supported physical keyboard. Operation without a USB serial monitor has been demonstrated on rev 1.3 hardware; not all power-on conditions or rev 3.0 hardware have been verified.
