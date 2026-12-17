# Reproducible CM13 source set

All notes are in English. This records the source state found in `/srv/android/cm13` and the replay patches under `system-patches/replay/` and `frameworks-patches/replay/`.

## Project inventory

The labels below identify the originating requested fix. **OTHER** items are preserved in the project snapshot patch and described explicitly so they are not silently omitted.

| Project | Classification | Changes preserved |
| --- | --- | --- |
| `bionic` | **OTHER: Adreno linker support** | Device-scoped SDK 23 text relocation exception for the six installed Adreno files. Existing focused source patch is `device/samsung/kylessopen/patches/bionic-adreno200-textrels.patch`; full diff is in `system-patches/replay/bionic.patch`. |
| `frameworks/av` | **0009 + OTHER** | 0009 encoder timestamp handling; `CameraSource.cpp` Samsung `nv21` string compatibility; `MPEG4Writer` early-stop handling to avoid empty tracks. Full diff: `frameworks-patches/replay/frameworks-av.patch`. |
| `frameworks/base` | **0005, framework BT auto-start, OTHER** | SystemUI wallpaper on low-RAM, HWUI `EGL_BAD_ALLOC` recovery, asset-atlas null guard, classic-Bluetooth transition from BLE_ON to ON, and LockSettings rejecting nonempty credentials when no hash is enrolled. Full diff: `frameworks-patches/replay/frameworks-base.patch`. |
| `frameworks/native` | **framework patch 0002 + OTHER** | Legacy unsupported fence-wait handling; invalid framebuffer FPS fallback; zero initialization for optional Exynos layer-region storage. Full diff: `frameworks-patches/replay/frameworks-native.patch`. |
| `hardware/libhardware_legacy` | **0006** | AR6003 firmware path selection is a no-op for `sta`, `ap`, and `p2p`, because this device has one firmware image and no `wlan/fwpath` parameter. `system-patches/replay/hardware-libhardware-legacy.patch`. |
| `hardware/ril` | **0003** | QCRIL v6 card-status layout and unsolicited/request compatibility. `system-patches/replay/hardware-ril.patch`. |
| `packages/apps/Browser` | **0004** | Software rendering on kylessopen. `system-patches/replay/packages-browser.patch`. |
| `packages/apps/Camera2` | **0007 / Camera2 APK source** | Selects PhotoModule and the native HAL1 camera path on kylessopen. The APK is built from source; no APK is committed. `system-patches/replay/packages-camera2.patch`. |
| `packages/apps/Gallery2` | **OTHER** | Passes `EXTRA_FINISH_ON_COMPLETION=false` when opening a video from Gallery, so playback does not finish the originating gallery flow. `system-patches/replay/packages-gallery2.patch`. |
| `packages/apps/Settings` | **OTHER** | Adds connected Wi-Fi hotspot client display and English/Turkish strings. Two previously untracked XML resources are included in `system-patches/replay/packages-settings.patch`. |
| `packages/apps/Snap` | **OTHER** | Avoids keeping the camera open across module switches and routes video preview taps to focus/metering instead of snapshot capture. `system-patches/replay/packages-snap.patch`. |
| `system/bt` | **OTHER: Bluetooth parser safety** | Adds end-pointer checks to hands-free `+CMER`/`+BAC` parsers. `system-patches/replay/system-bt.patch`. |
| `system/core` | **0008 + OTHER** | 0008 bounded `LogKlog` parser; init change calls `security_setenforce(false)`; two trailing whitespace-only lines. The init change forces permissive mode independently of the kernel command line and is intentionally called out for build review. `system-patches/replay/system-core.patch`. |
| `system/netd` | **0002 + OTHER** | UID-range route-rule fallback and route diagnostics; removes `wowlan_triggers=any` from generated SoftAP hostapd config. `system-patches/replay/system-netd.patch`. |
| `system/vold` | **0001** | Uses the kernel-supported five-field software dm-crypt table. Do not run encryption tests. `system-patches/replay/system-vold.patch`. |
| `build` | **OTHER: TWRP ZIP marker** | Adds `ui_print("NothingnessN");` as the first generated OTA updater-script command. `system-patches/replay/build-releasetools-nothingnessn.patch`. |

### Device and proprietary source inputs

- **VERIFIED (source, handoff tree):** the device project already contains the source-built `libbt-vendor`, `btmac`, `libcamsh`, and their `Android.mk`/product wiring. These are source files in `device/samsung/kylessopen`; the corresponding project in `/srv/android/cm13` has matching source content.
- **SOURCE-ONLY:** `device/samsung/kylessopen/proprietary-files.txt` now lists the RIL/QMI and camera files needed by the product. `extract-files.sh` and `setup-makefiles.sh` regenerate the vendor makefile and copy files from the owner's provisioned dump. Proprietary binaries are not stored in this repo.
- **TEMPORARILY VERIFIED (makefile inspection):** Camera2 is included by `device/samsung/kylessopen/cm.mk` inheriting `generic_no_telephony.mk`, which lists `Camera2`. `device.mk` inherits the generated vendor makefile and packages `libcamsh` and `libbt-vendor`.
- **NOT TESTED:** clean-dump extraction and package resolution after replay, and actual no-bind-mount runtime behavior on the phone.

The dirty `vendor/samsung/kylessopen` checkout contains generated makefiles and an extracted proprietary tree. Those binaries and generated outputs are **not committed**; rerun device extraction from the owner's local dump after applying the source snapshots. The expanded device proprietary file list makes the RIL pair and camera userspace flow through that generator instead of relying on manually mounted copies.

## Kernel checkout state

The separate `/srv/android/cm13/kernel/samsung/kylessopen` worktree is dirty in:

- `arch/arm/mach-msm/board-kyle.c` — existing RAM console reservation change (**matches kernel patch 0008**).
- `drivers/net/wireless/ath/ath6kl/htc.c` — receive bundling guard (**matches kernel patch 0007**).
- `security/selinux/hooks.c` — labels `rootfs` as supporting SELinux labels (**OTHER**, currently not represented by the listed kernel patch files).

`kernel-patches/0009-max17048-reject-incomplete-measurement-reads.patch` is **NOT APPLIED**; `git apply --check` succeeds against this checkout, and no MAX17048 file is modified. The rootfs SELinux delta is not part of the platform replay script; it remains an unapproved kernel change and must not be silently included in a kernel build. Preserve the user’s protected touch/overclock hashes.

## Snapshot replay

`tools/replay-source-snapshots.sh` validates exact base commits, requires clean platform project checkouts, checks every patch first, and then applies all snapshots. Run it only in a temporary clone. Never run it against `/srv/android/cm13`, which remains the owner's live baseline tree. These full snapshots include the older focused 0001–0009 changes; do **not** apply the focused historical patch files on top of the snapshots.

The vendor generated makefiles and binary files are recreated separately:

```bash
cd /srv/android/cm13
device/samsung/kylessopen/extract-files.sh "$DUMP"
```

`DUMP` must point to the owner’s provisioned dump containing `system/`. Keep the dump and extracted binaries outside Git.
