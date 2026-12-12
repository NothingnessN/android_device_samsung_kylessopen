# Reference-solution study: CM13-Y300, I8552-CM and adeii

**UNBUILT / UNVERIFIED.** This file records what was actually read from the three reference projects and what the GT-S7560 port may reuse. It does not claim that any reference build boots, and no reference image was run.

Study date: 2026-12-12. Only individual files and tree listings were fetched from GitHub; no repository was cloned and no `repo sync` was run. The retained copies are in `~/kylessopen-refs/` (persistent); `/tmp/opencode/refs` is only a cache.

## 1. Provenance

| Project | Branch | HEAD at study time | Key files read (file commit) |
| --- | --- | --- | --- |
| `CM13-Y300/android_device_huawei_msm7x27a-common` | `cm-13.0` | `39caea697e5cc25f5d4a1a8b4f5c9a9b11610678` | `BoardConfigCommon.mk` (`78fea2e61a59`), `msm7x27a.mk` (`08c4075ac20f`), `patches/bionic/0001-cortex-a5-support.patch` (`ffaa097f463c`), `patches/frameworks_native/0001-Select-texture-target-based-on-pixel-format.patch` (`f93f232420f8`) |
| `CM13-Y300/android_hardware_qcom_display-caf` | `cm-13.0` | `59c9c5dad8c7e3d2bf9921a1c946e8c246c53fea` | `common.mk`, `libgralloc/alloc_controller.cpp` (`088e03e5ea85`), `libgenlock/genlock.cpp` (`f2c6c29f4519`), `libhwcomposer/hwc.cpp` (`acd8c599fff4`) |
| `CM13-Y300/proprietary_vendor_huawei` | `cm-13.0` | `ddce58834df4f0c45851398f432569ee4d6750d8` | `msm7x27a-common/proprietary/vendor/lib/**` tree and three graphics ELFs |
| `I8552-CM/android_device_msm7627a-common` | `cm-13.0` | `309a39514d1cb29af3160b349e681171c2201f23` | `BoardConfigCommon.mk` (`dbffd4d5a136`), `libshims/Android.mk` (`fd42e72c16d3`), `libhardware_legacy/wifi/wifi.c` (`81c0d7ffd382`) |
| `I8552-CM/android_device_delos3geur-uncommon` | `cm-13.0` | `ffee788a65ada680d6aecbc671ae2f1f7fc098d3` | `BoardConfig.mk`, `cm_delos3geur.mk`, `ril/JSRQualcommRIL.java` |
| `I8552-CM/android_hardware_qcom_display-caf` | `cm-14.1` | `e3702f8b9058c84ada6de3c22279524e356c0bd6` | tree listing, `libgralloc/alloc_controller.cpp` (ION-only) |
| `I8552-CM/android_hardware_qcom_display-legacy` | `cm-11.0` | `919ff44fa2505ebcc2cf91ea1d01386151f4247b` | `common.mk`, `libgralloc/{Android.mk,alloc_controller.cpp,pmemalloc.cpp,pmem_bestfit_alloc.cpp,ashmemalloc.cpp}`, `libgenlock/genlock.cpp` |
| `I8552-CM/android_vendor_msm7627a-common` | `cm-13.0` | `663e34034a00bad73230ab7dbe2cb927b5ad309f` | `proprietary/vendor/lib/egl/eglsubAndroid.so` (`c573177f0be7`) |
| `I8552-CM/android_kernel_arubaslim` | `mm6.0` | `aade88cd972ba99b4542a2f8d504cadd3d21c268` | `arch/arm/configs/{delos_defconfig,arubaslim_defconfig}` |
| `SlimLP-Y300/chil360-kernel` | `mm6.0` | not resolved | `arch/arm/configs/u8833_defconfig` |
| `adeii/exCM-LineageOS` | `cm-13.0` | `0d5e3f0d861f8d837f1763fd4f5bd05e9c885772` | `default.xml` (`0dfbf9a39cdf`), `huawei.xml` (`f45997b3e50a`), `patched/u8833-BoardConfig.mk` |
| `SlimRoms/android_external_stlport` | `mm6.0` | `176973f0a182bab49f43993aefa34e0d76790ac9` | manifest pin only; source not built here |

Labels used below: **reuse as is**, **adapt**, **not applicable**, **unknown**.

## 2. What the reference binaries actually contain

### 2.1 `eglsubAndroid.so` comparison

Both reference vendor trees install the EGL companion under `/vendor/lib/egl/`, not `/system/lib/egl/`. The two copies are byte-identical.

| Property | GT-S7560 CM11 blob | CM13-Y300 | I8552-CM |
| --- | --- | --- | --- |
| Size | 29,916 | 38,128 | 38,128 |
| SHA-256 | `fe31c605b104d63380ab99f42811bb42a559995324dc5475ee61adbca551adae` | `555d9d6f882ab302f36486402bc7675ea1f16446d05b50dde1887de7ffa450c7` | same as CM13-Y300 |
| SONAME | `eglsubAndroid.so` | `eglsubAndroid.so` | `eglsubAndroid.so` |
| `DT_TEXTREL` | present (`SYMBOLIC TEXTREL BIND_NOW`) | absent (`SYMBOLIC BIND_NOW`) | absent |
| `DT_NEEDED` for EGL | `libEGL_adreno200.so` | `libEGL_adreno.so` | `libEGL_adreno.so` |
| genlock | `libgenlock.so` + three `genlock_*` imports | none | none |
| native sync | none | `libsync.so`, `sync_wait` | `libsync.so`, `sync_wait` |
| `libgui.so` | needed | not needed | not needed |
| old display ABI | `getDisplayInfo(int, DisplayInfo*)` import | no such import | no such import |
| `GetScreenInfo` function | present at `0x15f8` | removed | removed |
| Adreno support library | none | `libadreno_utils.so` | `libadreno_utils.so` |
| KGSL timestamp call | `gsl_add_timestamp_event` | `gsl_device_3d_add_fence_event` | same as CM13-Y300 |

The reference files are a **newer Adreno driver generation**. They avoid both blockers of the ICS blobs: they do not request text relocations and they do not call the removed integer `getDisplayInfo`. Copying them onto this phone is not a drop-in replacement: their `libgsl.so` is built for a 3.4 KGSL ABI, uses `libsync` fence events and expects `libadreno_utils.so`; this port's kernel is 3.0 with the older KGSL interface.

**Lead check:** the statement "Y300 and I8552 `eglsubAndroid.so` also import the old `getDisplayInfo` and have `TEXTREL`" is **false for the studied HEADs**. It is true for the GT-S7560 ICS blob, and it may be true of other vendor dumps not present in these trees. The table above is from the actual binaries at the pinned vendor commits.

### 2.2 GT-S7560 `getDisplayInfo` call site

The local blob has exactly one call to the legacy entry, inside `GetScreenInfo`. Reproduce it with:

```bash
arm-none-eabi-objdump -d -M force-thumb \
  --start-address=0x15f8 --stop-address=0x1748 \
  system/lib/egl/eglsubAndroid.so
```

The same instruction stream is readable with the local LLVM toolchain:

```bash
~/nothing-toolchain/clang/bin/llvm-objdump -d --triple=thumbv7-none-eabi \
  --start-address=0x15f8 --stop-address=0x1748 \
  ~/kylessopen-s7560/device/prebuilt/system/lib/egl/eglsubAndroid.so
```

Relevant instructions (Thumb, addresses from the linked blob):

| Address | Instruction | Meaning |
| --- | --- | --- |
| `0x1626` | `movs r0, #24`; `blx 0x1304` | allocate 24 bytes (`operator new`) |
| `0x162e` | `blx 0x1310` | `SurfaceComposerClient::SurfaceComposerClient()` on that 24-byte object |
| `0x1636` | `movs r1, #32`; `str r1, [sp, #28]` | write `32` at output-struct offset 8 (legacy `PixelFormatInfo::version`) |
| `0x163c` | `add r1, sp, #20` | output struct starts at `sp+20` |
| `0x163e` | `blx 0x131c` | `getDisplayInfo(displayId = 0, info = sp+20)` |
| `0x1642` | `cbnz r0, ...` | non-zero `status_t` takes the error path |
| `0x164a`, `0x1670` | `vldr s1, [sp,#72]`; `vldr s5, [sp,#76]` | read `xdpi` at struct offset 52 and `ydpi` at 56 |

The caller computes `int(value + 0.5) * (100/2.54)` from those two floats and ignores every other field.

Compiling the confirmed ICS headers for ARM32 (`g++ -m32`) gives exactly the offsets in the instructions:

| Field | Offset | Size |
| --- | ---: | ---: |
| `w` | 0 | 4 |
| `h` | 4 | 4 |
| `PixelFormatInfo` | 8 | 32 |
| `PixelFormatInfo::version` | 8 | 4 (blob writes 32 = `sizeof(PixelFormatInfo)`) |
| `orientation` | 40 | 1 |
| `reserved[3]` | 41 | 3 |
| `fps` | 44 | 4 |
| `density` | 48 | 4 |
| `xdpi` | 52 | 4 |
| `ydpi` | 56 | 4 |
| **total** | | **60** |

`sizeof(PixelFormatInfo) == 32` and `sizeof(DisplayInfo) == 60` on LP32. This removes the earlier guess: the layout is now tied to both the headers and the matched call site. The shim must build this 60-byte legacy object, not pass CM13's `DisplayInfo` (whose `xdpi` is at offset 8).

The 24-byte allocation also matches the CM13 `SurfaceComposerClient` LP32 layout if its members are `RefBase` (8) + `Mutex` (4) + `status_t` (4) + `sp` (4) + reference (4) = 24. That is a static sum, not a runtime proof; the shim/constructor combination still needs an on-device test.

### 2.3 `libgsl.so` text relocations

| Property | GT-S7560 CM11 | CM13-Y300 |
| --- | --- | --- |
| Size | 54,588 | 63,060 |
| SHA-256 | `66f653c796c8e40fbc538deaadc7b55a958f6589172807131173d09996b7f1a6` | `d3c0074c7842fdbdb833502f86530e6c384d18caec5dccf7522dcaee5b54b852` |
| `DT_TEXTREL` | **yes** | **no** |

The lead that Y300 `libgsl.so` has no text relocations is confirmed. The GT-S7560 `libgsl.so` does, so it remains inside the six-file bionic exception.

## 3. Kernel and allocator differences

| Property | GT-S7560 (this port) | CM13-Y300 | I8552-CM (delos3geur) |
| --- | --- | --- | --- |
| Kernel | 3.0.101 KarmaKernel | 3.4.110 | 3.4.0 |
| `CONFIG_ION` | **off** | on | on |
| `CONFIG_SYNC` / `CONFIG_SW_SYNC` | **off / off** | on / on | on / on |
| `CONFIG_ANDROID_PMEM` | on | not selected | on (delos); off (arubaslim) |
| `CONFIG_GENLOCK` | on | on | on |
| `CONFIG_MSM_KGSL` | on | on | on |
| gralloc allocator | PMEM bestfit + ashmem | ION only | ION in CM13 tree; PMEM/ashmem code exists in the cm-11.0 legacy tree |
| HWC retirement | no sync fence; checked fb post required | retire fence requested | retire fence requested |

The allocator difference is decisive. CM13-Y300 and I8552's CM13 display trees call `new IonController()` unconditionally; their kernels provide ION. This kernel has no ION device registration and does not select the driver, so those trees cannot allocate a buffer here. I8552's older `android_hardware_qcom_display-legacy` `cm-11.0` tree contains the PMEM best-fit, ashmem and optional ION implementations in one `alloc_controller.cpp`, and `libgralloc/Android.mk` selects PMEM/ashmem when `TARGET_USES_ION` is not `true`. That is the matching reference for this phone.

## 4. Subsystem-by-subsystem solution table

The "local plan" column is the proposed GT-S7560 action; every cell remains **UNBUILT / UNVERIFIED** until it is compiled and tested.

| Subsystem | CM13-Y300 | I8552-CM | adeii/exCM-LineageOS | Local plan and reason |
| --- | --- | --- | --- | --- |
| **Adreno text relocations** | **not applicable.** Its Adreno set is a newer, non-textrel generation in `/vendor/lib/egl`; no bionic textrel patch is present. The device tree only patches Cortex-A5 support. | **not applicable.** Same byte-identical `eglsubAndroid.so` and same newer driver family; no textrel patch. | **not applicable.** Inherits the CM13-Y300/Huawei trees; no independent graphics patch. | **Keep the ICS blobs and the verified device-local bionic exception.** Replacing them with the reference blobs would require a 3.4 KGSL ABI, `libsync`, `libadreno_utils` and a different EGL SONAME. That is more work and is not proven on this kernel. |
| **`getDisplayInfo`** | **not applicable.** The newer `eglsubAndroid.so` has no `getDisplayInfo` import and no `GetScreenInfo` function. | **not applicable.** Byte-identical to CM13-Y300. | **not applicable.** No implementation supplied. | **Adapt with a small device shim.** The matched ICS call site needs a 60-byte legacy `DisplayInfo` with `xdpi`/`ydpi` at +52/+56; CM13's struct puts `xdpi` at +8. Build the legacy object from CM13 `getDisplayInfo`/`getDisplayConfigs` output and export only the legacy symbol. The 24-byte client constructor is layout-compatible by static size, but needs a runtime check. |
| **gralloc / framebuffer / HWC** | **not applicable as-is.** `libgralloc` is ION-only and its HWC requests retire fences; the kernel is 3.4 with ION and sync. Useful only as an API reference. | **not applicable as-is for the CM13 tree** (ION-only). **Adapt** its `cm-11.0` `display-legacy` allocator: PMEM best-fit, ashmem fallback and optional ION in one controller; `TARGET_USES_ION` unset selects PMEM/ashmem. | **not applicable.** No display solution beyond the CM13-Y300 tree. | **Adapt the PMEM/ashmem legacy allocator and start with no HWC.** Keep the Kyle CM11/Kirmaniarslan legacy gralloc/genlock line (already selected in `PORTING_NOTES.md`) and CM13's framebuffer HWC for first light. Do not port ION or the retire-fence HWC in the boot stage; that is a kernel+display rewrite, not the least-work path. |
| **genlock** | **adapt.** Builds `libgenlock` from `display-caf`; `genlock.cpp` at `f2c6c29f4519`. | **adapt.** Builds `libgenlock` from `display-legacy`; `genlock.cpp` at `919ff44f`. | **not applicable.** No independent genlock work. | **Adapt the legacy `libgenlock` source** (same C entry points the ICS blob imports) and keep the kernel `CONFIG_GENLOCK=y`. Verify the NEW/EXPORT/ATTACH and cleanup paths against CM13's `native_handle` ownership. |
| **STLport** | **adapt.** `PRODUCT_PACKAGES += libstlport`; source comes from the manifest's `external/stlport`, not from the vendor blob tree. | **adapt.** `PRODUCT_PACKAGES += libstlport`; same source-build approach. | **reuse as is (source pin).** `huawei.xml` adds `SlimRoms/android_external_stlport` at `mm6.0`, `176973f0a182`. | **Restore `external/stlport` from the SlimRoms `mm6.0` pin and build `libstlport.so`.** This is the least-work way to satisfy the blob's SONAME. The build and the exact `St` mangling are unverified. Do not substitute `libstdc++` or a renamed libc++. |
| **RIL** | **not applicable.** `TARGET_RIL_VARIANT := caf`, `BOARD_PROVIDES_LIBRIL := true`, source-built `libril`, Huawei QMI/ONCRPC blobs. Different modem and vendor family. | **adapt.** `TARGET_RIL_VARIANT := legacy`, `BOARD_RIL_CLASS`, `JSRQualcommRIL.java`, `hardware_ril-legacy` `cm-14.1`. Closest to Kyle's Samsung `SamsungRIL.java`. | **not applicable.** Huawei RIL only. | **Adapt the I8552 Samsung legacy RIL path** and compare it with Kyle's CM11 RIL class. Keep the existing CM13 telephony/`rild` compatibility work for a later stage; no radio change in the boot-first milestone. |
| **Audio** | **adapt.** QCOM legacy ALSA HAL source, `TARGET_PROVIDES_LIBAUDIO`, `BOARD_USES_LEGACY_ALSA_AUDIO`, builds `audio.primary.msm7x27a`. Huawei pin switching and calibration. | **adapt.** Samsung msm7x27a ALSA HAL in `delos3geur-uncommon`; builds `audio.primary.msm7x27a` and `audio_policy.msm7x27a`; `USE_CUSTOM_AUDIO_POLICY`. | **not applicable.** Huawei audio only. | **Adapt the I8552 Samsung HAL delta onto Kyle's existing audio sources.** Preserve the local requirement for `audio.primary.default`; the reference module name is `audio.primary.msm7x27a`. No hardware-audio work before boot/display/touch/ADB. |
| **Camera** | **adapt.** `USE_DEVICE_SPECIFIC_CAMERA := true`; QCameraHAL/MSM7x27A source and `camera.msm7x27a`; Huawei sensors. | **adapt.** QCameraHAL/MSM7x27A source in the uncommon tree; `camera.msm7x27a`; Samsung sensors and blobs. `USE_DEVICE_SPECIFIC_CAMERA` is not enabled in its board config. | **not applicable.** Huawei camera only. | **Adapt the I8552 Samsung QCameraHAL source and sensor/blob configuration** after boot. It is closer to Kyle than Huawei, but no sensor or blob identity has been matched yet. |
| **Wi-Fi** | **adapt.** Atheros AR6003 `ath6kl`; `wifi.interface=eth0`, Huawei `caldata`/power parameters and `ar6000.ko` build rules. | **adapt.** Atheros AR6003 `ath6kl`; `wifi.interface=wlan`, `WIFI_MAC_FROM_NV`, custom `libhardware_legacy/wifi/wifi.c` at `81c0d7ffd382`. | **not applicable.** Huawei `ath6kl`/`eth0` configuration. | **Reuse Kyle's own `ath6kl` configuration first.** This kernel already selects `CONFIG_ATH6KL=m`, uses `wlan0`, and the vendor firmware is present. If CM13's `wifi.c`/wpa_supplicant needs the newer Samsung glue, adapt I8552's `wifi.c`; do not copy Huawei's `eth0`/calibration setup. |

### 4.1 Summary of the least-work decisions

- **Do not replace the graphics blobs.** The reference drivers are newer and kernel-coupled; the ICS set already matches this KGSL generation. The cost is the existing textrel exception plus one small display shim.
- **Do not port ION or retire fences for first light.** Both reference display trees assume ION + sync in the kernel; this kernel has neither. The PMEM/ashmem legacy allocator and framebuffer HWC are the shortest path to a visible image, and the reference `display-legacy` source proves that allocator exists.
- **Reuse `external/stlport` from the SlimRoms `mm6.0` pin.** Both reference device trees build `libstlport` from source, so a prebuilt blob is not required.
- **Use I8552 for Samsung RIL/audio/camera deltas; use Kyle for Wi-Fi and display.** CM13-Y300 is a Huawei donor, useful mainly for the CM13 build plumbing and the `msm7x27a` display API shape.
