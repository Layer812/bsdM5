# R12 native LCD application/SIMH overlay

This is the public application-side source update, not a complete NuttX firmware build.
It supersedes the R10 application overlay (do not stack the two). Existing public base
sources and the R10 historical overlay remain intact.

From the root of a clean public repository working tree:

```sh
git apply --check validation/r12-native/APP_SOURCE.patch
git apply validation/r12-native/APP_SOURCE.patch
```

The 11-file overlay is formed from the preceding public R10 source overlay, replacing
its terminal section with the exact R12 terminal postimage. All 10 other postimages
match the previous public overlay. [APP_SOURCE_PINS.json](APP_SOURCE_PINS.json)
records the public pre/post Git blob IDs. The overlay applied cleanly to the
public preimages, and the reconstructed LCD terminal Git blob is exactly
`b4c226e40abde0b52931f2a5186e0a3b51b1f4db`, the R12 ONEFILE build gate.
The original R12 terminal-only delta is preserved separately as
[R12_LCD_ORIGINAL.patch](R12_LCD_ORIGINAL.patch); its preimage is the private staged
keylag terminal and it is **not** an additional public patch to apply.

The logical portrait-to-landscape address calculation is now common to both native
panels: `(v.yres-1u-x)*stride+y`. Partial flushes select the corresponding
physical row range, and existing input coordinate mapping is unchanged.
There is no panel-specific application branch or extra rotation framebuffer.

The standalone LCD changes have been submitted upstream in
[apache/nuttx#24742](https://github.com/apache/nuttx/pull/24742) (Draft). The BSD
integrated NuttX tree, low-level PR02/PR08 patches, private build scripts, disk
and separate ROM data are not published here. The submitted LCD branch is not
a replacement for the full integrated BSD tree. Source notices are retained.

[Validation and ROM packaging status](../../docs/R12_VALIDATION.md).
