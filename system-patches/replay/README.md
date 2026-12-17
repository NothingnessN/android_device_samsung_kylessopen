# Full CM13 source snapshots

These project snapshots preserve the complete text-source diff currently
present in the named `/srv/android/cm13` projects, including changes that also
appear in the older focused patches in `system-patches/` and
`frameworks-patches/`. Apply the snapshots with
`tools/replay-source-snapshots.sh`; **do not also apply the older focused
patches**, or changes will be duplicated.

The snapshots are pinned to the base commit IDs recorded in
`SOURCE_SET_2026-12-17.md`. They contain source text only. Proprietary blobs are
retrieved from the owner's local system dump with the device tree's
`extract-files.sh`; no binary or device identifier is included here.

`build-releasetools-nothingnessn.patch` makes generated OTA updater scripts print
`NothingnessN` as their first command. Check the resulting ZIP's
`META-INF/com/google/android/updater-script` before using TWRP.

After `extract-files.sh`, run the camera blob patcher before the build. It
resolves the generated hash-named proprietary directory and applies the
idempotent `libcamsh.so`/HMI and camera-size edits locally. The patched blobs
remain outside Git.

The `system/core` snapshot preserves the current source change that calls
`security_setenforce(false)`. It forces permissive mode even when a kernel
command line requests enforcing. Review this behavior and verify the built
ramdisk command line and `getenforce`; the current userdebug device config also
requests permissive mode.
