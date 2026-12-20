# Copyright audit / 著作権監査

Reviewed baseline: `60a6fa2c14e641e0107835d7ef229f190187b916`. Source/script/config files examined: 89. Owner confirmed 2026-12-20: Layer812 and contributors for project-original code. This is a file-content audit, not independent evidence of every historic contribution's origin.

## 2026-12-20: standalone console and copyright audit

- 70 existing project files: copyright owner added (Layer812 and contributors); existing MIT declarations retained. Previously unmarked confirmed project-original helpers/tests use MIT, consistent with the public project license. Two newly written standalone helpers/tests plus one output regression script also use MIT.
- Existing SIMH and bitmap-font copyright notices retained. SIMH standalone-console patch attribution is separate and uses that file's existing SIMH terms. Seven uncertain-origin files are listed below; their notices and terms remain untouched until verified.
- Original code intended for direct Apache NuttX contribution will use Apache License 2.0 and the upstream-required header on approval of provenance. Existing third-party code is not relicensed; see https://nuttx.apache.org/docs/latest/contributing/workflow.html . Modified NuttX kernel and board port remain outside this public tree.
- Standalone (default): dedicated app task-group standard streams redirected to /dev/null before initial diagnostics. SIMH POSIX console output still feeds LCD/VT100 and C6 UI observer; no synchronous write to serial. Hardware keyboard and boot FIFO remain connected. Serial console/debug is opt-in via CONFIG_EXAMPLES_SIMHP4_BSD_SERIAL_DEBUG=y and may block if unread.
- Host tests passed: R42 C6 + VT100 + UI macro, SD staging, A164, USB HID, RAM-COW, unread-pipe and closed-fd console tests, extracted production SIMH output path with LCD/C6 callbacks and serial opt-in. No cross-build, flash or hardware verification performed.
- Remaining target checks: verify `CONFIG_DEV_NULL`, app launched in its own task group (not a shared NSH descriptor table), board boot log/USB driver never waits on host, cold boot from independent power without USB-C serial cable, LCD and physical keyboard, network macro, USB connected/unread, log suppression, timing. Early stdout/stderr diagnostics are discarded in standalone mode; LCD early-error reporting is still an open item. Debug build preserves previous serial behavior.

## New notices on 70 existing files

- `nuttx_bsd_singleuser/c6/hosted_v1.c`
- `nuttx_bsd_singleuser/c6/hosted_v1.h`
- `nuttx_bsd_singleuser/c6/pxc6_board_api.h`
- `nuttx_bsd_singleuser/c6/pxc6_scan.c`
- `nuttx_bsd_singleuser/c6/pxc6_scan.h`
- `nuttx_bsd_singleuser/c6/pxnet_netdev.h`
- `nuttx_bsd_singleuser/c6/pxnet_queue.h`
- `nuttx_bsd_singleuser/c6/tab5_scan_proto_r10.c`
- `nuttx_bsd_singleuser/c6/tab5_scan_proto_r10.h`
- `nuttx_bsd_singleuser/nuttx_app/CMakeLists.txt`
- `nuttx_bsd_singleuser/nuttx_app/Kconfig`
- `nuttx_bsd_singleuser/nuttx_app/simhbsd_main.c`
- `nuttx_bsd_singleuser/src/bsd_a164_keyboard.c`
- `nuttx_bsd_singleuser/src/bsd_a164_keyboard.h`
- `nuttx_bsd_singleuser/src/bsd_board_psram.h`
- `nuttx_bsd_singleuser/src/bsd_board_psram_nuttx.c`
- `nuttx_bsd_singleuser/src/bsd_c6_ui.c`
- `nuttx_bsd_singleuser/src/bsd_c6_ui.h`
- `nuttx_bsd_singleuser/src/bsd_c6_wifi.c`
- `nuttx_bsd_singleuser/src/bsd_c6_wifi.h`
- `nuttx_bsd_singleuser/src/bsd_guest_boot_worker.c`
- `nuttx_bsd_singleuser/src/bsd_guest_boot_worker.h`
- `nuttx_bsd_singleuser/src/bsd_guest_session.c`
- `nuttx_bsd_singleuser/src/bsd_guest_session.h`
- `nuttx_bsd_singleuser/src/bsd_lcd_terminal.c`
- `nuttx_bsd_singleuser/src/bsd_lcd_terminal.h`
- `nuttx_bsd_singleuser/src/bsd_nuttx_guestnet_disabled.c`
- `nuttx_bsd_singleuser/src/bsd_nuttx_guestnet_tap.c`
- `nuttx_bsd_singleuser/src/bsd_nuttx_guestnet_tap.h`
- `nuttx_bsd_singleuser/src/bsd_nuttx_scp_spawn.c`
- `nuttx_bsd_singleuser/src/bsd_nuttx_sock_disabled.c`
- `nuttx_bsd_singleuser/src/bsd_nuttx_spawn_disabled.c`
- `nuttx_bsd_singleuser/src/bsd_ramcow.c`
- `nuttx_bsd_singleuser/src/bsd_ramcow.h`
- `nuttx_bsd_singleuser/src/bsd_rq0_nuttx.c`
- `nuttx_bsd_singleuser/src/bsd_rq0_nuttx.h`
- `nuttx_bsd_singleuser/src/bsd_rq0_runtime.c`
- `nuttx_bsd_singleuser/src/bsd_rq0_runtime.h`
- `nuttx_bsd_singleuser/src/bsd_singleuser_boot.c`
- `nuttx_bsd_singleuser/src/bsd_singleuser_boot.h`
- `nuttx_bsd_singleuser/src/bsd_usb_hid_ascii.h`
- `nuttx_bsd_singleuser/src/bsd_usb_keyboard.c`
- `nuttx_bsd_singleuser/src/bsd_usb_keyboard.h`
- `nuttx_bsd_singleuser/src/bsd_vax_boot_port.c`
- `nuttx_bsd_singleuser/src/bsd_vax_boot_port.h`
- `nuttx_bsd_singleuser/src/bsd_vax_guest_ram.c`
- `nuttx_bsd_singleuser/src/bsd_vax_guest_ram.h`
- `nuttx_bsd_singleuser/src/bsd_vax_keyboard_nuttx.c`
- `nuttx_bsd_singleuser/src/bsd_vax_keyboard_nuttx.h`
- `nuttx_bsd_singleuser/src/bsd_vax_monotonic.c`
- `nuttx_bsd_singleuser/src/bsd_vax_monotonic.h`
- `nuttx_bsd_singleuser/src/simhp4_nuttx_singleuser.c`
- `nuttx_bsd_singleuser/src/simhp4_nuttx_singleuser.h`
- `nuttx_bsd_singleuser/tests/r42/fixtures/bsd_a164_keyboard.h`
- `nuttx_bsd_singleuser/tests/r42/fixtures/bsd_lcd_terminal.h`
- `nuttx_bsd_singleuser/tests/r42/fixtures/bsd_usb_keyboard.h`
- `nuttx_bsd_singleuser/tests/r42/run_host.sh`
- `nuttx_bsd_singleuser/tests/r42/test_ui.c`
- `nuttx_bsd_singleuser/tests/r42/test_vt100.py`
- `nuttx_bsd_singleuser/tests/run_r28_c6_host.py`
- `nuttx_bsd_singleuser/tests/test_prepare_new_sd.py`
- `nuttx_bsd_singleuser/tests/test_r25_a164.c`
- `nuttx_bsd_singleuser/tests/test_r26_usb_hid.c`
- `nuttx_bsd_singleuser/tests/test_r28_c6_scan.c`
- `nuttx_bsd_singleuser/tests/test_r28_c6_sta.c`
- `nuttx_bsd_singleuser/tests/test_ramcow.c`
- `nuttx_bsd_singleuser/tools/prepare_new_sd.py`
- `simh/include/simhp4_vax630_esp_preinclude.h`
- `simh/overlay/r71_guestnet.h`
- `simh/prepare_sources.py`

## Original upstream notices preserved (12)

- `nuttx_bsd_singleuser/src/bsd_lcd_font8x8.h`
- `simh/native/pdp11_xq_nuttx.c`
- `simh/native/rq_nuttx.c`
- `simh/native/sim_console_nuttx.c`
- `simh/native/simhp4_vax630_io_esp_r14e.c`
- `simh/native/simhp4_vax630_sysdev_esp_r14h.c`
- `simh/native/vax630_stddev_nuttx.c`
- `simh/native/vax_cpu_nuttx.c`
- `simh/overlay/PDP11/pdp11_io_lib.c`
- `simh/overlay/sim_disk.c`
- `simh/overlay/sim_ether.c`
- `simh/overlay/sim_rev.h`

## Pending provenance / 要確認 (7)

| File | Review needed |
| --- | --- |
| `nuttx_bsd_singleuser/src/bsd_a164_ascii.h` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `nuttx_bsd_singleuser/src/bsd_usbhs_nuttx.c` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `nuttx_bsd_singleuser/src/dwc2_esp32_nuttx.h` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `nuttx_bsd_singleuser/src/tusb_config.h` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `nuttx_bsd_singleuser/tests/r42/fixtures/nuttx/input/touchscreen.h` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `simh/native/vax_syslist_nuttx.c` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |
| `simh/overlay/r71_sim_ether_wrap.inc` | Compare with original X68KTab5, Espressif, TinyUSB, NuttX, or SIMH source as applicable; confirm exact origin, owner, and permission; do not change existing notices. |

No blanket license is asserted over these files. Review against exact historical upstream commits before releasing as a formal distribution or submitting to NuttX. The project owner's confirmation applies only to genuinely original files.
