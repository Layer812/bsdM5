# Tab5 native SDMMC RW + SDIO Wi-Fi: BSD integration validation

**2026-12-29 (JST) · bsdM5 R9 FIX5 development build · PASS for the tested workload**

This is downstream integration evidence for two planned Apache NuttX contributions:
PR02 (native SDMMC four-bit read/write, R5.5 RC2) and PR08 (ESP32-C6
SDIO networking), assembled in the bsdM5 development port with shared-host
arbitration (R8/R9 integration). PR02 and PR08 are local work-item identifiers,
not Apache NuttX pull-request numbers.

## Hardware and configuration

- M5Stack Tab5, ESP32-P4 silicon revision 1.3, ST7123 LCD; ESP32-C6 firmware 1.4.1.
- The BSD guest is 4.3BSD Quasijarus running under SIMH (MicroVAX II).
- Native four-bit SDMMC (slot 0) accesses the FAT volume containing
  `QUASDISK.DSK`; the same SD host services the C6 SDIO connection (slot 1).
- Direct RQ0 read/write mode: guest disk data are written to the existing
  image; the adapter requests file synchronization before reporting a successful
  write. This is a destructive-test-capable mode: use a backed-up test image.
- NuttX base: `1eedefaeb0fd1b89a091c7f5b0860b4b624beb7b` plus downstream
  integration; NuttX Apps base: `5879808b8ee175d9a3e77954014c38aef8ee8019`.
- A legacy SCR receive-setup backport corresponds to the existing upstream
  [MMCSD fix](https://github.com/apache/nuttx/commit/873f5ea4c68ac6aae216ac0fcc0620279bb9b77b).
  The BSD-specific writable-profile guard selects a coherent native RW/FAT RW
  configuration. These are distinct from the candidate driver change sets.

## Validation results

The tester exercised the integrated firmware on physical hardware, not a
host-only simulation. The serial excerpt and the tester's observation of the
guest LCD are separate evidence sources.

| Test | Result | Evidence |
| --- | --- | --- |
| RQ0 existing disk image opened directly | PASS | Serial |
| First native disk write and file synchronization (16 sectors, 8192 bytes) | PASS | Serial |
| C6 shared slot initialization, firmware 1.4.1, wlan0 registered and up | PASS | Serial |
| C6 secured AP association | PASS | Serial |
| Traffic through the C6 network interface | 47 TX / 772 RX, 5 drops, fault=0 | Serial driver counters |
| Guest external IPv4 ping while testing SD file write/readback | Replies received | Tester observation of BSD LCD |
| Guest file copy/sync and comparison (`cmp`) in that session | No comparison error | Tester observation of BSD LCD |

The first-write record is the initial write in the session; sustained concurrent
throughput was not measured. The file comparison and ping results were reported
by the tester rather than captured from the guest terminal in the serial log.

### Serial evidence (selected lines, same session)

```text
R9_RW_DIRECT_DISK_ATTACHED QUASDISK.DSK (direct disk)
R9_RW_DIRECT_FIRST_WRITE_SYNC_PASS sectors=16
C6BOOT begin shared_slot=1
R7 SLOT1 shared rc=0
R4 sdio_probe fn1 block512 rc=0
R2E response id=606 uid=1 rc=0 version=1.4.1 check=NONE
R4 register name=wlan0 rc=0
C6BOOT end stage=REGISTER cmd=53 rc=0
R4 ifup rc=0
F1 VERIFIED ram=1 connect=1 mode=3
R5 JOIN rc=0
R5 DATA tx=47 rx=772 drop=5 fault=0
```

Earlier independent tests also qualified the SDMMC RC2 read/write and final CMD18
handling, and the C6 candidate's short read comparison and IPv4 ping checks.
Those tests are separate from this downstream BSD integration test.

## Source and scope

The application updates are available as a [source overlay](../validation/r9-fix5/README.md)
against the pinned public R42 application source; the original WebBurner preview
remains unchanged. Low-level NuttX board and driver changes remain subject to
upstream review and the project's existing publication policy. This page records
the tested coexistence of the downstream driver candidates, not a claim that
the independent upstream patch series have already been merged.

The results do not establish ESP32-P4 rev 3.0 compatibility, sustained throughput,
all-network stability, or filesystem power-loss durability.

### Suggested upstream PR references

**PR02 (native SDMMC):** In addition to the standalone SDMMC tests, we exercised
the candidate in bsdM5 on ESP32-P4 rev 1.3 with the companion C6 SDIO network
interface active on the shared host. The BSD tester received external ping
replies and reported no error from the guest file comparison after writing
and syncing the file. [Integration validation](https://github.com/Layer812/bsdM5/blob/main/docs/PR02_PR08_VALIDATION.md).

**PR08 (SDIO Wi-Fi):** We also exercised the ESP32-C6 SDIO network candidate
with native SDMMC read/write enabled in the same bsdM5 session. The driver
reported successful association, traffic counters (TX=47, RX=772, drop=5,
fault=0), and the tester confirmed external ping replies and an error-free
guest file comparison. [Integration validation](https://github.com/Layer812/bsdM5/blob/main/docs/PR02_PR08_VALIDATION.md).

## 日本語

2026年12月29日、M5Stack Tab5（ESP32-P4 rev 1.3 / ST7123）で
PR02 R5.5 RC2 のネイティブ4bit SDMMC RWとPR08のESP32-C6 SDIO Wi-Fiを、
BSD R9 FIX5 の共通ホスト制御下で統合検証しました。C6の接続と通信、
BSDゲストでのPING応答・SDファイルの書き込み、同期、cmpでエラーなしを
確認しました。実機での共存動作の根拠として各PRから本ページを参照します。
現状は提出前の開発版であり、公開ファームウェアの更新や上流マージを意味しません。
