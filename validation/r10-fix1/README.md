# R10 LCD AUTO FIX1 — application and SIMH source overlay

The [hardware-validated R10 FIX1 app](../../docs/R10_VALIDATION.md) combines the prior R42 source preview, native direct disk RW, PR08 standard ESP-Hosted application bridge, input diagnostics and corrected ST7121 display orientation. Both LCD types share the same firmware; touch remains unchanged. The application uses WPA2 and no persistent Wi-Fi credential storage.

- `APP_SOURCE.patch`: public application/SIMH overlay reconstructed from the fixed R42 public source, previously verified R9 overlay, and exact R10 staging edits. It preserves public attribution and source-layout adjustments; the standalone serial guards are retained. Includes the new MIT-marked `bsd_hosted_bridge.c`.
- `APP_SOURCE_PINS.json`: exact public base/postimage Git blob IDs.
- No private NuttX kernel/board patches, guest disk or separate ROM data. Full firmware construction requires the separately maintained NuttX platform; the public overlay is for source inspection, not a standalone build.

Apply to a separate checkout (does not flash or modify SD):

```sh
git clone https://github.com/Layer812/bsdM5.git
cd bsdM5
patchfile="$(pwd)/validation/r10-fix1/APP_SOURCE.patch"
git worktree add --detach ../bsdM5-r10-app 9273e77fd9d4d3aaf94b390d1772cb37139db966
git -C ../bsdM5-r10-app apply --check "$patchfile"
git -C ../bsdM5-r10-app apply "$patchfile"
```

The public R42 snapshot and R9 validation are retained. R10 writes to the original disk image, so back it up before use. Source overlay checks do not establish a public standalone cross-build.

日本語：R42公開ソースに対する、R10 FIX1のアプリ・SIMH差分です。既存著作権表示を維持し、NuttX本体・ボードの改修は規約準拠後に公開します。
