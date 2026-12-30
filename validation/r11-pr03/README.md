# BSDM5 R11 / PR03 R3 candidate (application-only source delta)

The stable R10 FIX1 remains on the published release branch. This candidate
requires the separately maintained PR03 R3 hardware LCD driver (ST7121 DCS
0x36=0x03). It removes the old panel-specific framebuffer mapping while
keeping the ordinary landscape transform and existing touch conversion.
No change to SD, Wi-Fi, kernel or SIMH behaviour.

Source reconstruction in a fresh worktree of the public repository:
1. Check out public base 9273e77fd9d4d3aaf94b390d1772cb37139db966.
2. Apply validation/r10-fix1/APP_SOURCE.patch from the existing R10 branch as
   documented there.
3. Apply this directory's APP_ORIENTATION.patch with git apply --check first.
   APP_SOURCE_PINS.json identifies the exact base/postimage file hashes.

This candidate overlay is not a standalone public firmware build; no private
NuttX source, ROM, disk image or personal data is included. The public
R10 source/ROM remains the validated release. Owner reported standalone
PR03 display/touch success on both Tab5 LCD variants. The R11 integration
target build/COM9 flash/auto-start was observed, but full BSD regression
including guest boot, SD persistence and Wi-Fi is still pending.
