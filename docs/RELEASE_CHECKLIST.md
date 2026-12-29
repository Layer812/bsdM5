# Compatibility and source availability / 対応状況

The experimental firmware is available via [M5Stack WebBurner](https://burner.m5stack.com/8LSQ7V). See [README](../README.md) and the [user guide](USER_GUIDE.md).

| Item / 項目 | Status / 状況 |
| --- | --- |
| ESP32-P4 rev 1.3 | Hardware operation demonstrated / 実機動作確認済み |
| ESP32-P4 rev 3.0 | Not yet verified / 未確認 |
| LCD, Wi-Fi, touch, operation without a PC serial monitor | Demonstrated on rev 1.3 / rev 1.3 で確認歴あり |
| USB keyboard, network stability | Full coverage not yet verified / 全キー・各ネットワーク環境は未確認 |
| Guest disk writes (WebBurner R42 preview) | Volatile RAM-COW; changes lost on restart / 再起動で消える揮発性の変更 |
| R9 FIX5 development validation | Native 4-bit SDMMC RW and SDIO Wi-Fi coexistence demonstrated on rev 1.3 / [実機検証記録](PR02_PR08_VALIDATION.md)（WebBurner未更新） |
| Complete source-to-firmware build from this repository | Not yet available / 未対応 |

Please share hardware reports through [GitHub Issues](https://github.com/Layer812/bsdM5/issues). See [source availability](SOURCE.md), [copyright and provenance](COPYRIGHT_AUDIT.md), and [licenses](../LICENSE.md). Third-party rights and unresolved provenance remain subject to their own terms.
