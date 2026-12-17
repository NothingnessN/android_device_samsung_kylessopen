# Framework / SystemUI patches

For a clean, reproducible source replay, use
[`../system-patches/replay/README.md`](../system-patches/replay/README.md) and
`tools/replay-source-snapshots.sh`. The `frameworks-patches/replay/` snapshots
preserve each complete modified framework project. Do not apply the focused
patches below on top of those snapshots.

The handoff tree contains only device, kernel and vendor sources. Changes to
`frameworks/base` are kept here as patches and applied to the full build tree
at `/srv/android/cm13`.

## 0001-SystemUI-show-wallpaper-behind-panel-on-low-ram.patch

With `ro.config.low_ram=true`, `ActivityManager.isHighEndGfx()` returns false.
`PhoneStatusBar` then painted the whole notification/keyguard panel with the
opaque `notification_panel_solid_background`, which covers the wallpaper that
the keyguard window still asks the window manager to show via
`FLAG_SHOW_WALLPAPER`.

The patch keeps the panel transparent in every bar state, so the wallpaper is
visible both on the lock screen and behind the pulled-down notification/Quick
Settings shade.  The normal `ScrimController` gradient still dims the
background for readability, matching a high-end device.  This supersedes the
earlier keyguard-only variant.

Apply from the root of the full CM13 tree:

    git apply /path/to/0001-SystemUI-show-wallpaper-behind-panel-on-low-ram.patch

Then rebuild `SystemUI` or the system image.

## 0002-native-Proceed-on-unsupported-legacy-fence-wait.patch

The 3.0 kernel has no Android sync driver, but the CM11 Adreno 200 EGL blob
uses the deprecated `ANativeWindow::dequeueBuffer` callback during window
resizes.  `Surface::hook_dequeueBuffer_DEPRECATED` then calls
`Fence::waitForever()`, whose `sync_wait()` ioctl fails with `ENOSYS`.  The
blob turns that into `EGL_BAD_ALLOC`, and `libhwui` aborts the app.

The patch treats `ENOSYS`/`ENOTTY` from the deprecated fence wait as "no
kernel fence on this device" and proceeds.  Buffer ownership is still
serialized by the legacy PMEM/genlock path.  This is the rapid double-tap
window-resize crash observed in the 2026-12-13 logs.

Apply from the root of the full CM13 tree:

    git apply /path/to/0002-native-Proceed-on-unsupported-legacy-fence-wait.patch

Then rebuild `libgui` or the system image.
