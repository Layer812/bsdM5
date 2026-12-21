# bsdM5 public release checklist / 公開チェックリスト

**Current state:** R42 source preview only. This list is not a claim of release readiness.

## Documentation / provenance
- [x] Public application and SIMH port code deposited
- [x] Open SIMH source pinned by Git commit and Git object manifest
- [x] User-facing network instructions and disk-source reference
- [x] Third-party attribution and license guide
- [x] Development rule and handoff ledger
- [ ] Every file classified by origin, rightsholder, and license; resolve unlicensed/ambiguous cases
- [ ] ROM/guest disk legal review performed separately; do not distribute unless permitted

## Build closure
- [ ] Apache NuttX platform/board modifications conform to NuttX coding rules
- [ ] Exact toolchain, NuttX/Apps and ESP32-P4 board integration revisions pinned
- [ ] All upstream code/headers legally and technically available to build
- [ ] Clean source-stage and host tests run and logged against published ref
- [ ] Complete cross-build and link pass reproducibly from permitted sources
- [ ] Flash image layout and APP-only procedure documented after verifying actual partition map

## Hardware verification (individual PASS evidence required)
- [ ] Tab5 boots published build into actual 4.3BSD shell
- [ ] MicroVAX CPU/MMU/clock/console, RQ/MSCP and guest disk read-only verified
- [ ] RAM-COW writes visible to guest; source disk unchanged; reset behavior confirmed
- [ ] LCD 1280x720 terminal; A164/USB key, Shift and symbol mapping
- [ ] C6 Wi-Fi scan, credentials, DHCP and disconnect/reconnect
- [ ] BSD qe0, 10.88.0.1 gateway, external IP NAT44 and packet-loss measurement
- [ ] Network security documentation remains accurate: no inbound exposure, Telnet plaintext
- [ ] No SD writes, flashing or other destructive actions during documentation-only checks

Every checked item must refer to a reproducible test, log, commit and hardware identifier; past versions are historical evidence only.

## Standalone / licensing follow-up
- [x] Project-original per-file notices added; existing third-party notices preserved
- [x] Host unread-pipe, closed standard descriptors, LCD/C6 output and serial debug opt-in tests
- [ ] Resolve uncertain provenance (docs/COPYRIGHT_AUDIT.md), retain original licenses
- [ ] Apply Apache-2.0 and ASF header to confirmed original direct NuttX contributions
- [ ] Verify dedicated application task group and /dev/null availability in target build
- [ ] Independent power cold boot (no PC or USB serial monitor), also USB connected with monitor closed; LCD, keyboard, network and timing regression
- [ ] Verify board startup/logging and USB driver cannot block on an absent or unread host; retain on-device error status

## Production ESP32-P4 Tab5 release gate (2026-12-20)
- [ ] Current Tab5: exact candidate verified on hardware
- [ ] Production ESP32-P4 Tab5: board/chip revision and memory/flash layout confirmed, same acceptance suite passed with USB serial monitor absent
- [ ] User's final release approval after standards/rights review; no full firmware publication before this

## Current-board partial evidence (2026-12-21)
- User confirmed Wi-Fi and USB-disconnected operation on the internal FIX1 candidate.
- [x] Internal FIX2 touch response: user reports normal operation of the previously problematic buttons. This is qualitative hardware evidence, not completion of the ten-tap/held-press/boundary test or full regression suite.
- [x] User guide describes Wi-Fi setup, credential non-persistence, and each MACRO shell step, including offline conditions and interpretation of ping results.
- [ ] Exact FIX2 image hashes, quantitative touch acceptance, full current-board regression, production-board testing, licensing and standards review remain open. Public preview is not a firmware release.
