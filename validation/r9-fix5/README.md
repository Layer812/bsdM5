# R9 FIX5 application source overlay

Development-validation source accompanying the [hardware evidence](../../docs/PR02_PR08_VALIDATION.md).
The existing public R42 source preview and WebBurner image are not replaced.

- `APP_SOURCE.patch`: the nine changed application/SIMH source files from the
  tested R9 FIX5 staging, expressed against the public R42 snapshot, preserving
  public copyright attribution. This includes the R42-derived touch/UI changes,
  direct file-backed RQ0 read/write, and input/console instrumentation.
- `APP_SOURCE_PINS.json`: public preimage and overlay postimage Git blob IDs,
  and the corresponding tested-stage source preimage IDs. The public application
  overlay was checked with `git apply --check`, applied to the exact public
  source blobs, and all nine postimages were verified.
- The tested integration also needs NuttX board/SDMMC/SDIO changes, not
  distributed in this public source preview. These are being prepared for
  Apache NuttX review under the existing publication policy.

To inspect the R9 application sources in a separate worktree (source only):

```sh
git clone https://github.com/Layer812/bsdM5.git
cd bsdM5
patchfile="$(pwd)/validation/r9-fix5/APP_SOURCE.patch"
git worktree add --detach ../bsdM5-r9-app 9273e77fd9d4d3aaf94b390d1772cb37139db966
git -C ../bsdM5-r9-app apply --check "$patchfile"
git -C ../bsdM5-r9-app apply "$patchfile"
```

This is not a complete firmware build recipe and does not flash a device or
modify an SD card. The development image's direct RW path is not the volatile
RAM-COW behavior of the older public firmware. Use only a backed-up test image
with direct RW. No disk image, ROM data or credentials are distributed.

## 日本語

R9 FIX5の実機検証に使用したアプリ／SIMH側の差分を、公開R42正本から
再現できる形で収録しました。公開済みR42・WebBurnerは変更せず、実機検証版を
別管理します。NuttXの低レベルドライバ差分は従来の公開方針に従います。
