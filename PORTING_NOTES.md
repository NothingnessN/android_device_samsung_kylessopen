# GT-S7560 (kylessopen) → CM13 porting notes

**2026-12-17 durum eki:** Güncel doğrulamalar, açık grafik/BT sorunları ve
batarya kaynak haritası [VALIDATION_2026-12-17.md](VALIDATION_2026-12-17.md)
dosyasında. Aşağıdaki UNBUILT bölümleri tarihsel aşama kayıtlarıdır.

**Current stage:** 4 — Adreno 200 design and server handoff (Tasks 1–2). **Port status: UNBUILT / UNVERIFIED.**

**Prepared:** `cm_kylessopen-userdebug` for Android 6.0.1, using the copied KarmaKernel working tree and `TARGET_KERNEL_CONFIG := karma_defconfig`. The first milestone is the launcher with display, touch, and USB ADB.

**Boot blockers:** Both ramdisks must load v30 policy. The product still lacks a GLES2 window and presentation path for SurfaceFlinger and HWUI. [Stage 4](#stage-4-graphics-decision) selects CM11 Adreno on CM13 with a PMEM/genlock allocator and checked framebuffer post. See [BUILD_RUNBOOK.md](BUILD_RUNBOOK.md) for the server and handset gates.

## Local source of truth

Paths in the recon below are relative to `~/kylessopen-s7560` unless stated otherwise.

| Component | Baseline | Contents |
| --- | --- | --- |
| `device/` | `S7560/m` at `666fc991859d` | CM11 product, ramdisk, recovery hooks, overlays, userspace kernel headers, audio and lights sources, Java RIL source, GPU and other prebuilts. |
| `KarmaKernel/` | **Working tree**, clean at `890f44ee69ce5bc5a9a46e8d2ab248931ef4d19d` when copied | Linux 3.0.101 by the top-level `Makefile`. `arch/arm/configs/karma_defconfig` is the sole kernel config for this port. It selects MSM7x27A, `CONFIG_MACH_KYLE=y`, and `CONFIG_MACH_KYLE_HWREV=0x1`. The generated 3.0.8 comment in the defconfig is stale. |
| `vendor/` | `e0ffab17398d` | Camera, sensors and Qualcomm modem/media blobs, Wi-Fi firmware, charging assets, prebuilt daemons, and vendor makefiles. |

**Stale defconfig references in the supplied trees:**

- `device/BoardConfig.mk:38` selects `franken_defconfig`. The separate CM13 copy selects `karma_defconfig`.
- `device/setup-makefiles.sh:5` sets `TARGET_KERNEL_CONFIG=cyanogenmod_kyle02_defconfig`. The script never reads that assignment. No other active references to those old config names were found in the supplied kernel or vendor trees.
- For provenance, kernel commit `87749ba29a9f` renamed `franken_defconfig` to `karma_defconfig` and changed the local version suffix. The recon and subsequent patches use the current KarmaKernel and `karma_defconfig`.

### User changes, must be preserved

- **Touch no-sleep:** `KarmaKernel/drivers/input/touchscreen/melfas_ts.c` registers `melfas_ts_early_suspend()` and `melfas_ts_late_resume()`. On the enabled `CONFIG_HAS_EARLYSUSPEND` path these callbacks log and leave the Melfas controller and IRQ active when the screen blanks and wakes. The separate power-cycle recovery and GPIO handling in this driver are also part of the baseline. Keep the Kyle Melfas and early-suspend config selections intact when changing the defconfig.
- **1380 MHz CPU maximum (current protected user change):** the active `/srv/android/cm13/kernel/samsung/kylessopen/arch/arm/mach-msm/acpuclock-7201.c:234` GSM kylessopen PLL4 entry is `1380000` kHz, and its `Kconfig:1429` `MSM_CPU_FREQ_MAX` default is also `1380000`. The running handset reports `scaling_max_freq=1380000` and exposes `1380000` in `scaling_available_frequencies`; all new performance measurements use this ceiling. The current hashes are recorded below. The archived `KarmaKernel` input and the separate local CM13 kernel copy still contain the earlier 1360000-kHz entry and are not the source of the running 1380-MHz baseline.

Stage 2 copied the entire `~/kylessopen-s7560/KarmaKernel` working tree to `~/kylessopen-cm13/kernel/samsung/kylessopen/`, including its independent Git history. `cmp` and SHA-256 matched at copy time. The table below records the current protected files in the active `/srv/android/cm13` source. The `/srv` tree is read-only for this work; compare its hashes after **every** external kernel change or replayed patch. The older copy hashes are retained as provenance in the following note. The defconfig hash records the starting point; required config changes belong in `karma_defconfig` and must preserve the selected Melfas and early-suspend paths.

| Path relative to kernel root | Current `/srv/android/cm13` SHA-256 |
| --- | --- |
| `drivers/input/touchscreen/melfas_ts.c` | `af0cf04535d7de03f02ea54d9ab778c24ef1c416b1301c1fd39730241164da6f` |
| `arch/arm/mach-msm/acpuclock-7201.c` | `050dc76caa746f97e258b1b1022aa9408706311bd607bbfc915937dd10749961` |
| `arch/arm/mach-msm/Kconfig` | `b5b5b2f52822a7601145cf262279f149ad9fd7192b175febfa6a16cb08b15b6b` |
| `arch/arm/configs/karma_defconfig` (baseline) | `94a06e0b555aef5ddd5cd90248582c605d58d807c9db8182051eeb601ce68759` |

**Copy provenance:** the separate archived `~/kylessopen-s7560/KarmaKernel` and
`~/kylessopen-cm13/kernel/samsung/kylessopen` copies still have
`acpuclock-7201.c` SHA-256
`bd64e5d55481615f86b4c17f8d41b769d39509261cb62bd5609976b336b44ed3` and the
1360000-kHz entry. Their `arch/arm/mach-msm/Kconfig` SHA-256 is
`3c0b03bdd3f570cd3b7088a2eb1fa4d6fadf1916dd1a411867d1f654b18f9506`, with a
1360000-kHz default. They remain untouched; do not use those hashes to describe
the running 1380-MHz kernel.

## Stage 4 graphics decision

**Stay on Android 6.0.1. Use hardware GLES2 for the launcher.** Offloading shading and composition to Adreno 200 leaves the single Cortex-A5 available for input, layout and app work. Confidence is **medium** in the choice of stack and **low** in a working, smooth launcher until it runs on the phone. The first ABI blocker is the EGL companion's caller-owned display data. The hardest correctness problem is proving when a producer may overwrite a buffer: GPU completion and the panel's last DMA read are separate events. Mesa 9.0.3 Gallium softpipe is a separate first-light image if Adreno is blocked. It can isolate a driver failure but cannot predict hardware launcher performance.

### Chosen path for first light

**Decision (UNBUILT / UNVERIFIED): keep the stock ICS Adreno 200 userspace, add three small local adaptations, and defer everything else.** The stack is:

1. the six stock split Adreno ELFs plus `libgsl.so`, `libsc-a2xx.so` and the Yamato firmware, unchanged;
2. the device-local bionic textrel exception already committed in `device/samsung/kylessopen/patches/bionic-adreno200-textrels.patch` (`4fd4cba`);
3. one `getDisplayInfo` compatibility shim that fills the 60-byte ICS `DisplayInfo` the blob actually reads (evidence in [`eglsub-disasm.txt`](eglsub-disasm.txt));
4. `libstlport.so` built from the SlimRoms `external/stlport` `mm6.0` pin;
5. the Kyle/`display-legacy` PMEM best-fit + ashmem gralloc and `libgenlock` source, adapted to CM13 HAL headers;
6. A default-off, device-local CPU-copy **HWC 1.0** is now the selected experiment. MDP3.03 copybit remains disabled because its PPP completion wait cannot report all interrupted/error paths safely. With `debug.kyle.hwc=0`, SurfaceFlinger uses GLES composition and the HWC performs the normal EGL swap; SELinux remains **permissive**.

Why this path and not the reference stacks, from the evidence in [`REFERENCE_SOLUTIONS.md`](REFERENCE_SOLUTIONS.md):

- **The reference Adreno blobs are a newer, kernel-coupled generation.** CM13-Y300 and I8552 ship an identical 38,128-byte `eglsubAndroid.so` with no textrel and no `getDisplayInfo`, but it needs `libsync.so`, `sync_wait`, `gsl_device_3d_add_fence_event`, `libadreno_utils.so`, the `libEGL_adreno.so` SONAME and a `libgsl.so` built for the 3.4 KGSL ABI. This kernel is 3.0.101 with the older KGSL interface and no sync framework. Adopting that set would mean porting KGSL, adding the Android sync core and replacing the whole EGL family — a kernel and display rewrite, not a bring-up step.
- **Both reference display trees are ION-only.** Their `alloc_controller.cpp` calls `new IonController()` unconditionally, and their kernels set `CONFIG_ION=y`. This kernel has `CONFIG_ION` unset and registers no ION device, so those trees cannot allocate a single buffer here. I8552's older `display-legacy` `cm-11.0` tree carries the PMEM best-fit, ashmem and optional ION paths in one controller, selected when `TARGET_USES_ION` is unset — exactly this board's situation, which is why it is the allocator reference.
- **The blob's own allocator expectations are PMEM/ashmem and genlock.** `eglsubAndroid.so` imports `libgenlock.so` and the three `genlock_*` entry points, matching `CONFIG_GENLOCK=y` and the exported-lock model of the legacy gralloc. ION would add no capability this blob can use.
- **MDP HWC/copybit is disabled in this experiment.** A source audit found that PPP completion waits retry timeout/interruption indefinitely, while the kickoff wait ignores interruption and disables the PPP IRQ. A drain ioctl therefore cannot provide recoverable completion errors to HWC. The current HWC uses a genlock-protected CPU copy; it may be slower and must pass the documented A/B/A gate before any gain is claimed.
- **Softpipe is the fallback, not the default.** Mesa softpipe needs its own Android EGL state-tracker port, shares the identical MDP/framebuffer post path, and renders on the same single core. It is kept as a diagnostic to separate "Adreno driver failed" from "post/ownership failed", not as the first light image.

Bring-up order is **build → boot → display → touch → ADB → Wi-Fi → RIL → audio → camera → sensors**. One logical change per step, one commit per step, logs returned before the next step. SELinux stays **permissive** for the whole boot-first sequence; enforcing textrel, buffer-import and performance proofs are later work and must not gate the first frame. Nothing is flashed until stock backups and a Download Mode recovery path are verified.

### DisplayInfo shim and loader naming (implemented, untested)

The shim now exists at [`libshims/displayinfo`](device/samsung/kylessopen/libshims/displayinfo/displayinfo_shim.cpp) and exports the exact symbol the blob imports, `_ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE`, with `static_assert` checks that the LP32 legacy `PixelFormatInfo` is 32 bytes and `xdpi`/`ydpi` land at +52/+56. It fills board constants and does **not** call SurfaceFlinger, because `SurfaceFlinger::init` enters EGL before the display exists and a Binder round-trip there can deadlock. Replacing the constants with the CM13 `getDisplayConfigs` result is later work. Host compile and `nm` confirm the mangled name; the platform build and the phone are untested.

**Wiring correction.** cm-13.0 has no `TARGET_LD_SHIM_LIBS` board flag; that compile-time hook arrived in 2018. The CM13 linker reads the **environment variable** `LD_SHIM_LIBS` (prefix match, `requester|shim`), so `init.kylessopen.rc` exports it in `on early-init` before any service starts. Later, when enforcing policy is tested, the shim file needs a `system_file` label and the requester needs to be permitted to load it.

**Loader naming gap.** CM13's `Loader::load_driver` tries `libEGL.so`/`libEGL_*.so`, then `libGLESv1_CM_*` and `libGLESv2_*` in `/vendor/lib/egl` and `/system/lib/egl`; it no longer reads `egl.cfg`. The stock set has `libEGL_adreno200.so` and `libGLESv1_CM_adreno200.so`, but the ES2 driver is named `libGLESv2S3D_adreno200.so`, which does **not** match `libGLESv2_`. ES2 will not load until that file is also installed as `libGLESv2_adreno200.so` (copy or symlink). This is deferred to the blob-packaging step, not silently patched.

### Legacy graphics ELF dependency map

**UNBUILT / UNVERIFIED.** The [symbol ledger](BLOB_ELF_IMPORTS.md) classifies every reported import from the 22 files: **1,933 strong (`U`) + 15 weak (`w`) = 1,948 occurrences; 894 distinct names**. Follow a filename below for the literal names, their provider evidence and any ABI qualification. The ordered tags and imports come from the owner's `blob-elf-report.txt` (SHA-256 `1cae5986708e3fca39cd6ae81f876392691c62d594e1ba37c60a889caa7e00d8`); ten graphics export sections come from `blob-elf-defined.txt` (`215a0c7e38b7e8c5573b4b70a2dee14d0f8da335225ae4dd1db8fe20d7e0586b`). These are hashes of reports, not of binaries. Byte counts are reference metadata for the same paths in the [CM11 mirror](https://github.com/KylessPAC/android_device_samsung_kylessopen/tree/666fc991859d2e119d021d88fd8454b8f4e82fcd/prebuilt/system). A dash means the tag is absent from the report. Process roles are source-based predictions.

| Path below `/system/lib/` → imports | Mirror bytes | SONAME | `DT_NEEDED` (report order) | `DT_TEXTREL` / `DT_FLAGS` | `U` / `w` | Consumer / decision |
| --- | ---: | --- | --- | --- | ---: | --- |
| [`egl/eglsubAndroid.so`](BLOB_ELF_IMPORTS.md#elf-01) | 29,916 | `eglsubAndroid.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libhardware.so` `libui.so` `libgui.so` `libgenlock.so` `libEGL_adreno200.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 68 / 0 | EGL OS companion, including native-window/genlock and old display ABI. Required trial. |
| [`egl/libEGL_adreno200.so`](BLOB_ELF_IMPORTS.md#elf-02) | 133,052 | `libEGL_adreno200.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libhardware.so` `libgenlock.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 70 / 0 | Split EGL in SurfaceFlinger, bootanimation, Zygote/preloaded children or fresh app processes. Required. |
| [`egl/libGLESv1_CM_adreno200.so`](BLOB_ELF_IMPORTS.md#elf-03) | 198,036 | `libGLESv1_CM_adreno200.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 44 / 0 | ES1, including bootanimation; split loader. Required. |
| [`egl/libGLESv2S3D_adreno200.so`](BLOB_ELF_IMPORTS.md#elf-04) | 62,696 | `libGLESv2S3D_adreno200.so` | `libcutils.so` `libdl.so` `libgsl.so` `liblog.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 29 / 0 | Stereo auxiliary; no primary loader match for GLESv2 (no underscore after v2). Defer. |
| [`egl/libGLESv2_adreno200.so`](BLOB_ELF_IMPORTS.md#elf-05) | 730,684 | `libGLESv2_adreno200.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libstlport.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 82 / 7 | ES2 for RenderEngine and HWUI. Requires STLport by SONAME. Required. |
| [`egl/libq3dtools_adreno200.so`](BLOB_ELF_IMPORTS.md#elf-06) | 366,184 | `libq3dtools_adreno200.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libstlport.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 77 / 0 | Optional instrumentation candidate; no direct launcher dependency shown. Defer. |
| [`libC2D2.so`](BLOB_ELF_IMPORTS.md#elf-07) | 9,320 | `libC2D2.so` | `libdl.so` `libgsl.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 11 / 0 | 2D client with loader calls; no initial copybit. Defer. |
| [`libOpenVG.so`](BLOB_ELF_IMPORTS.md#elf-08) | 242,928 | `libOpenVG.so` | `liblog.so` `libcutils.so` `libdl.so` `libgsl.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 52 / 0 | OpenVG; no first-launcher consumer identified, no defined-symbol section. Defer. |
| [`libbluetooth.so`](BLOB_ELF_IMPORTS.md#elf-09) | 78,996 | `libbluetooth.so` | `libcutils.so` `liblog.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 47 / 0 | BlueZ support, not the CM13 system/bt ABI. Defer. |
| [`libbluetoothd.so`](BLOB_ELF_IMPORTS.md#elf-10) | 211,692 | `libbluetoothd.so` | `libdl.so` `libbluetooth.so` `libbtio.so` `libdbus.so` `liblog.so` `libcutils.so` `libglib.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 354 / 0 | BlueZ daemon library; GLib/D-Bus, SDP and HCI. Defer. |
| [`libbtio.so`](BLOB_ELF_IMPORTS.md#elf-11) | 13,760 | `libbtio.so` | `liblog.so` `libcutils.so` `libglib.so` `libbluetooth.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 36 / 0 | BlueZ I/O library for bluetoothd; needs the matching GLib/BlueZ set. Defer. |
| [`libc2d2_z180.so`](BLOB_ELF_IMPORTS.md#elf-12) | 58,832 | `libc2d2_z180.so` | `libgsl.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 38 / 0 | Vendor 2D backend candidate; no initial copybit. Defer. |
| [`libcm.so`](BLOB_ELF_IMPORTS.md#elf-13) | 235,316 | `libcm.so` | `liboncrpc.so` `libdiag.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 35 / 0 | Qualcomm call-manager RPC client. Duplicate device/vendor family unresolved. Defer. |
| [`libgsl.so`](BLOB_ELF_IMPORTS.md#elf-14) | 54,588 | `libgsl.so` | `libcutils.so` `libdl.so` `liblog.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 74 / 0 | Vendor OS/GPU support in rendering processes; KGSL ABI is a separate gate. Required. |
| [`libjni_latinime.so`](BLOB_ELF_IMPORTS.md#elf-15) | 497,108 | `libjni_latinimegoogle.so` | `libc.so` `libstdc++.so` `libm.so` `libdl.so` | — / — | 99 / 4 | IME app JNI; opposite SONAME, weak ARM EH. Use CM13-built IME. Defer. |
| [`libjni_latinimegoogle.so`](BLOB_ELF_IMPORTS.md#elf-16) | 476,620 | `libjni_latinime.so` | `libc.so` `libstdc++.so` `libm.so` `libdl.so` | — / — | 99 / 4 | IME app JNI; opposite SONAME, weak ARM EH. Use CM13-built IME. Defer. |
| [`libreference-ril.so`](BLOB_ELF_IMPORTS.md#elf-17) | 34,516 | `libreference-ril.so` | `liblog.so` `libcutils.so` `libutils.so` `libril.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 60 / 0 | Reference RIL plugin, not a renderer or selected modem stack. Defer. |
| [`libril-qc-1.so`](BLOB_ELF_IMPORTS.md#elf-18) | 1,615,208 | `libril-qc-1.so` | `liblog.so` `libcutils.so` `libutils.so` `libril.so` `libbinder.so` `liboncrpc.so` `libauth.so` `libcm.so` `libnv.so` `libpbmlib.so` `libwms.so` `libwmsts.so` `libril-qcril-hook-oem.so` `libqmi.so` `libdiag.so` `libhardware_legacy.so` `libdsutils.so` `libcrypto.so` `libdsi_netctrl.so` `libqdp.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 287 / 0 | Legacy rild plugin with ONCRPC and QMI; parity with the active CM11 pair unknown. Defer. |
| [`libril-qc-qmi-1.so`](BLOB_ELF_IMPORTS.md#elf-19) | 3,026,272 | `libril-qc-qmi-1.so` | `libdsutils.so` `liblog.so` `libcutils.so` `libutils.so` `libril.so` `libril-qcril-hook-oem.so` `libqmi.so` `libdiag.so` `libhardware_legacy.so` `libqmiservices.so` `libidl.so` `libcrypto.so` `libdsi_netctrl.so` `libqdp.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 204 / 0 | Alternative QMI RIL plugin with generated service objects; do not mix families. Defer. |
| [`libril-qcril-hook-oem.so`](BLOB_ELF_IMPORTS.md#elf-20) | 5,348 | `libril-qcril-hook-oem.so` | `liblog.so` `libcutils.so` `libutils.so` `libril.so` `libdiag.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 2 / 0 | OEM RIL hook; NEEDED names still obligatory with just two imports. Defer. |
| [`libril.so`](BLOB_ELF_IMPORTS.md#elf-21) | 62,076 | `libril.so` | `libutils.so` `libbinder.so` `liblog.so` `libcutils.so` `libhardware_legacy.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL` | 81 / 0 | Stock daemon bridge uses private Parcel ABI. Prefer source-built CM13 rild/libril later. Defer. |
| [`libsc-a2xx.so`](BLOB_ELF_IMPORTS.md#elf-22) | 1,510,260 | `libsc-a2xx.so` | `libgsl.so` `libdl.so` `libstlport.so` `libc.so` `libstdc++.so` `libm.so` | yes / `SYMBOLIC TEXTREL BIND_NOW` | 84 / 0 | ES2 shader compiler candidate, including first HWUI shader. Required trial; binding/load time unknown. |

All **11 graphics ELFs** request text relocation through both `DT_TEXTREL` and `DF_TEXTREL`. The only weak graphics imports are seven pthread names in GLES2; each LatinIME has four weak ARM exception/unwind names (including `__gnu_Unwind_Find_exidx`). The IME filenames and SONAMEs are reversed. Keep the CM13 IME. The only active proprietary mappings today are the two Yamato firmware files, which have no ELF imports.

**What closes by name:** `eglsubAndroid.so` needs `libEGL_adreno200.so` directly; that file defines `eglGetCurrentThreadState` (`0001a388 T`). Use the real thread-state object. The reported `gsl_*`, `os_*` and associated vendor data imports have definitions in `libgsl.so`; the per-file ledger identifies them individually. `libui.so` remains a needed library even though the companion shows no undefined `GraphicBuffer` method. By contrast, the integral `getDisplayInfo` entry is absent from CM13 `libgui`; its constructor import is a separate object-layout question. GLES2, the compiler and q3dtools need the **SONAME** `libstlport.so`, regardless of how many allocator symbols each imports. Neither the report nor a guessed forwarding symbol supplies that runtime or genlock.

**Remaining evidence:** `libOpenVG.so` has imports but no matched export section. Bluetooth and radio providers without matched definitions are explicitly unknown; old public source and Qualcomm SONAMEs in the ledger are leads only. For a server closure check, hash each authorized offline input, compare `readelf -hW -dW -Ws -V -rW` and `nm -D --defined-only` against the final ARM image, and resolve recursive dependencies in each actual load group. Capture lazy/absolute loads and caller layouts separately. Neither raw reports nor binaries are required to read the committed tables.

### Loading the Adreno stack

Install the six required driver files at the exact `/system/lib` paths in the table (2,656,536 mirror bytes; all eleven graphics files total 3,396,496). The Yamato firmware stays under `/system/etc/firmware/`. Preserve CM13's EGL/GLES wrappers. [`Loader.cpp`](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/opengl/libs/EGL/Loader.cpp) looks for a combined `libGLES` driver before split `libEGL`, `libGLESv1_CM` and `libGLESv2`; for each it tries exact then suffixed names in `/vendor/lib/egl` and `/system/lib/egl`. It opens the chosen file by absolute path with `RTLD_NOW | RTLD_LOCAL`. It does not read `egl.cfg`. This search does not add `egl/` to bionic's general dependency path. Verify the already-loaded EGL SONAME satisfies `eglsubAndroid`, and capture subsequent vendor `dlopen`/`dlsym` calls through first shader compilation. No reported `DT_NEEDED` edge forces S3D, q3dtools, OpenVG or C2D into this trial.

**SDK 23 text relocations.** In [CM13 bionic](https://github.com/LineageOS/android_bionic/blob/cm-13.0/linker/linker.cpp), `soinfo::prelink_image` recognizes `DT_TEXTREL` and `DT_FLAGS & DF_TEXTREL`; `soinfo::link_image` rejects fresh ARM loads above target 22 except the native/platform sentinel `__ANDROID_API__` (10000 in this tree). `USE_LEGACY_BLOBS` changes logging only. Zygote's default `EGL14.eglGetDisplay` can preload a driver before fork; the child sets its target through `RuntimeInit` → ART `VMRuntime` → bionic. Later loads can have different results. Test `eglInitialize` and shader compilation in both a native service and a fresh target-23 HWUI process.

The [device-local bionic patch](device/samsung/kylessopen/patches/bionic-adreno200-textrels.patch) enables an exception **only** for the `kylessopen` ARM linker built with `KYLESSOPEN_GRAPHICS=adreno200`, at target 23. It uses exact installed paths for those six files. It records eligibility after prelink, using the actual fd's `/proc/self/fd` path, offset zero, root ownership, regular-file mode with no group/other writes, and matching full `fstat`/`lstat` device and inode. The install directories and read-only system image are trusted; verify offline file digests when creating the image. Caller-supplied fd loads use a held duplicate. Failed/truncated path resolution, app copies and archive members cannot gain the exception; the ordinary name fallback is still usable for diagnostics. No basename, SONAME, environment variable or access to a shim selects it. The SDK ≤22 and platform-default paths, other targets and LP64 rejection retain CM13 behavior.

**Enforcing is a separate gate.** `bionic/linker/linker_phdr.cpp` maps file segments privately; for non-writable `PT_LOAD`s it drops `PROT_EXEC` while adding `PROT_WRITE`, then restores ELF protections after relocation, including temporary transitions for self-resolvers. Restore failures remain load failures; GNU RELRO still runs. Inspect program headers for W+X and check actual process maps. Kyle `mm/mprotect.c` accounts for `READ_IMPLIES_EXEC`; `security/selinux/hooks.c:selinux_file_mprotect` can require `file:execmod` on adding execute back to a COW file mapping (`default_noexec`, `anon_vma`, prior `VM_EXEC`). CM13 init requests `checkreqprot=0`. `external/sepolicy/domain.te` excludes `system_file` from an `execmod` **neverallow**, which grants no permission; app rules for data/APK files do not authorize `/system/lib/egl`. Record the effective domain, inode label, permissions, `mprotect` errno and AVCs. Broad `execmod`, permissive mode or inherited preload would not demonstrate an enforcing solution. If the exact libraries cannot load under an acceptable policy, stop the Adreno trial and use the separate softpipe image.

### Private ABI: display information and STLport

`eglsubAndroid.so` imports `_ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE`. The historic entry is **static**: an integer display ID, an output pointer, a `status_t` return and no `this`. CM13 [`SurfaceComposerClient.cpp`](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/libs/gui/SurfaceComposerClient.cpp) takes `const sp<IBinder>&`, selects the active config and assigns an entire CM13 `DisplayInfo`. The CM12.1 integer wrapper under `ICS_CAMERA_BLOB`/`MR0_CAMERA_BLOB` passes the same pointer through; that does not convert layouts.

| Source layout (ARM32) | What the adapter must establish |
| --- | --- |
| ICS `frameworks/base/include/ui/{DisplayInfo,PixelFormat}.h`: `w`, `h`, embedded `PixelFormatInfo`, orientation, then fps, density, xdpi, ydpi. The header implies `pixelFormatInfo` at byte 8, orientation at 40 and a 60-byte struct on LP32. | The actual caller allocation, alignment, field offsets, read/write widths and interpretation of pixel format. The inputs only show `000015f9 T GetScreenInfo` and the imports. They contain no call-site instructions; the ICS header is a candidate, not a blob fingerprint. |
| CM13 `frameworks/native/include/ui/DisplayInfo.h`: `w`, `h`, then xdpi, ydpi, fps, density, orientation, secure, timing fields and `colorTransform`. No embedded pixel-format description. | Read a **local** CM13 object; never pass legacy storage to this overload. Use the display's established native visual/format if the old call requires it; the logical display metrics do not identify RGBA/RGBX/RGB565 or channel layout. |

**Proposed adapter, gated on the matched binary:**

1. Inspect ARM/Thumb calls to the integral entry and the separate `_ZN7android21SurfaceComposerClientC1Ev` on the server. Record output bounds and subsequent loads, heap/stack size passed to the constructor, base classes, alignment, refcount/vtable and destruction. The old and current headers both name `mLock`, `mStatus`, `mClient`, `mComposer`; that is not a `sizeof` or binary compatibility test. An adapter for the static method cannot repair an undersized `this`.
2. Build a device PIC shim in `device/samsung/kylessopen/libshims/`, linked to CM13 `libgui`. Export only the legacy entry, using an assembler symbol alias and a distinctly named legacy output type. Make `eglsubAndroid.so` the requester of the shim. CM13 `LD_SHIM_LIBS` accepts `requester|shim`, opens the shim with `RTLD_GLOBAL` and adds it as a child. It ignores the environment for `AT_SECURE` and matches the requester by **prefix**. Use full installed paths, verify symbol resolution in SF and apps, and keep this mechanism independent of the textrel identity check. The CM13 overload must resolve in CM13 `libgui`.
3. Reject null output and unsupported IDs (start with the built-in main display). Obtain `SurfaceComposerClient::getBuiltInDisplay(id)`; reject a null token, call `getDisplayInfo(token, &current)` and propagate a failed `status_t`. Translate into local legacy storage of the **verified** layout: dimensions, rotation enum, fps, logical density and physical dpi in their original units; populate any required legacy `PixelFormatInfo` version, channel ranges and pixel sizes from the confirmed format. Write only the contracted result on success. Fail for unavailable format/fields. Check `sizeof`/`offsetof` on ARM and guard the caller buffer during server/device tests. A guessed partial struct or `memcpy` between versions is not an adapter.
4. Verify call timing: `SurfaceFlinger::init` holds `mStateLock` while initializing EGL, before setting up the primary display. `ComposerService::connectLocked` can wait for the service. An early call from SF back into its own Binder display query can hang. Trace the caller; require available display state and no re-entry, or design a validated early source for the required fields before using the shim there.

GLES2 has a `libstlport.so` dependency even without explicitly named STLport imports. The compiler and q3dtools need `std::__node_alloc::_M_allocate(size_t&)` and `_M_deallocate(void*, size_t)`; the compiler also needs `std::__stl_throw_length_error(char const*)`. The [5.1.1 STLport source](https://android.googlesource.com/platform/external/stlport/+/android-5.1.1_r38/) builds `libstlport` from `src/allocators.cpp` et al.; see `stlport/stl/_range_errors.c`. Prefer a real compatible ARM32 runtime built from matching sources, or a hash-identified offline provider after checking its own dependencies and textrels. Verify exact `St` namespace/mangling, 32-bit `size_t&`, allocator ownership, exception mode and dynamic exports against the [literal names](BLOB_ELF_IMPORTS.md#elf-22). CM13 bionic `libstdc++.so`, libc++ under a renamed SONAME, and malloc/return stubs do not implement this contract. Do not widen the six-file exception to accommodate an unexamined provider.

### PMEM/gralloc and the native buffer ABI

Use the [Kyle CM12.0 display tree `7f5a9871`](https://github.com/KylessOpenlp/android_hardware_qcom_display-legacy/tree/7f5a98713dc0e877a801101424a083ba5374aecd) and [device integration `de5a410c`](https://github.com/KylessOpenlp/android_device_samsung_kylessopen/tree/de5a410c8c4a5a65deaddb8bfce44b3a25b71158). Its `TARGET_QCOM_DISPLAY_VARIANT := legacy` top makefile includes more modules than the launcher needs. Select `libgralloc` (builds `gralloc.msm7x27a` and `libmemalloc`), `libgenlock`, and needed `libqdutils` dependencies only; build against CM13 HAL headers and the matching kernel ioctl ABI. `TARGET_USES_ION` unset selects `pmemalloc.cpp`, `pmem_bestfit_alloc.cpp` and `ashmemalloc.cpp`. `alloc_controller.cpp` prefers EBI PMEM and permits ashmem fallback for certain usages; verify the GPU can map each actual allocation. Kyle's default cached PMEM pool is 35 MiB, subject to boot override. Compare `drivers/misc/pmem.c` and `include/linux/android_pmem.h` for connect, map, aligned allocation, size and cache operations. A blob reference to `/dev/ion` is a test question, not an available allocator.

**App buffers under enforcing policy.** The [device labels](device/samsung/kylessopen/sepolicy/file_contexts) assign `/dev/pmem` to `graphics_device`. CM13 [`app.te`](https://github.com/LineageOS/android_external_sepolicy/blob/cm-13.0/app.te) forbids `untrusted_app` read/write on that character-device type. A connected PMEM fd is still opened on that node; the Stage 3 `selinux_binder_transfer_file` checks the recipient's file permissions even when SF allocated the buffer. Keep fbdev and the PMEM master in SF. For an app-visible UI buffer, test the Kyle allocator's explicit ashmem path (`GRALLOC_USAGE_PRIVATE_SYSTEM_HEAP`) in both processes. `kgsl.c:kgsl_setup_ashmem` requires the GPU MMU, a matching ashmem fd and a whole VMA starting at offset zero for `KGSL_USER_MEM_TYPE_ASHMEM`. Prove that this Adreno library actually uses a supported import and gets coherent pixels. If it requires PMEM for app windows, the current policy/allocator combination blocks that path.

* **Module boundary.** `hw_get_module("gralloc")` must resolve `system/lib/hw/gralloc.msm7x27a.so` in apps and SF; SF also opens its framebuffer device. Kyle `libgralloc/gralloc.cpp` sets `version_major: 1`, `version_minor: 0`; CM13 aliases the first field to `module_api_version` (value `1` = gralloc 0.1). Supply actual 0.1 register/unregister/lock/unlock callbacks. At ≥0.3 CM13 calls async hooks. In `GraphicBufferMapper.cpp` the older path calls `sync_wait` on a real acquire fd, ignores its return and closes it; unlock returns `-1`. Reject failed waits before mapping/reuse. Verify `HMI`, API values, and the chosen module path on the image.
* **Transport.** Kyle `libgralloc/gralloc_priv.h` expects a `native_handle` header, then two transported fds (`fd`, `genlockHandle`), then twelve ints in order: `magic='gmsm'`, `flags`, `size`, `offset`, `bufferType`, `base`, `gpuaddr`, `pid`, `format`, `width`, `height`, `genlockPrivFd`. CM13 `libs/ui/GraphicBuffer.cpp` sends an eleven-int `GBFR` header (including stride, ID, generation and counts), the fds out of band and all private ints as words. `unflatten` reconstructs the handle and calls `registerBuffer`. The two wire fds become recipient-local descriptors; the last int does **not** transport an open fd.
* **Import and cleanup.** Validate dimensions, byte range, flags, alignment, format and both fds before mapping. A transmitted pointer, PID or local fd does not establish a local registration. Recreate mappings and GPU association in the recipient, open `/dev/genlock` and attach to the exported lock. Unmap and close each owned fd once on unregister or failure. In Kyle `genlock.cpp`, failed NEW can reach cleanup with `lock.fd` uninitialized; failed ATTACH closes the borrowed exported fd through a local copy. Define ownership with CM13 `native_handle_close` before reusing those paths. Kyle `mapper.cpp` logs a failed cache flush and still clears the flush flag, and `AshmemAlloc::clean_buffer` logs an ioctl error but returns zero. Propagate failures before handoff.
* **Genlock.** Kyle `libgenlock/{genlock.cpp,genlock.h}` defines `USE_GENLOCK` and implements the C entries `genlock_lock_buffer`, `genlock_unlock_buffer`, `genlock_write_to_read`. `include/linux/genlock.h` and `drivers/base/genlock.c` implement NEW/EXPORT/ATTACH, DREADLOCK and `GENLOCK_WRITE_TO_READ`. Validate reader/writer exclusion, atomic downgrade, timeouts, cache clean/invalidate and cross-process attach/release on the **same allocation**. No `UNSYNCHRONIZED` flag on shared UI buffers. Lock acquisition alone is not a GPU-completion signal.
* **Blob-facing window.** `system/core/include/system/window.h` retains `ANativeWindowBuffer` dimensions, stride, format, usage and handle, and the deprecated `ANativeWindow` dequeue/lock/queue/cancel slots. `Surface.cpp` waits on the fence returned by deprecated dequeue, treats deprecated lock as a no-op, and queues/cancels with `-1`. CM13 `GraphicBuffer` wraps the native buffer via `ANativeObjectBase` and has private mapper, ownership, ID and generation state. Keep the C++ object and its refcount on the CM13 side. Check which callbacks/`perform` operations, handle offsets and ref hooks the exact blob uses; absence of a C++ import does not rule out inline access. Test a padded buffer sent through Binder in both directions, `EGL_NATIVE_BUFFER_ANDROID` import, external-texture sampling by SF and any HWUI 2D image use. Confirm data and lifetime after producer disconnect/reallocation. A default gralloc handle cannot be substituted solely because it passes `buffer_handle_t`.

**Superseded experiment choice:** use the default-off, minimal CPU-copy **HWC 1.0** in `HWC_DESIGN.md`. It marks only an exact full-screen opaque primary RGB layer as `HWC_OVERLAY`; it genlock-locks source and EGL framebuffer around a row copy and calls one EGL swap. Other layers remain GLES. `TARGET_NO_HW_VSYNC` stays true and the HWC supplies software vsync. It does not advertise HWC 1.1 or use release fences. CAF MDP copybit was examined but disabled: the device's PPP wait retries timeout/interruption indefinitely, while the kickoff wait can ignore an interruption and disable its IRQ. A drain blit therefore cannot guarantee recoverable error handling from userspace. The `MDP_DMA_P_DONE` panel-read and framebuffer ownership risks remain; see [HWC_DESIGN.md](HWC_DESIGN.md).

### Buffer ownership from render to panel

`Fence::NO_FENCE` means fd `-1`: there is nothing for `libsync` to wait on. It is correct only at a handoff where **all** prior access is complete, or where the previous owner uses independent storage that is itself protected against reuse. A PMEM fd, genlock fd and `EGLSyncKHR` are not Android native fences. Neither the Android sync core nor `kgsl_sync.o` is selected in this kernel tree. Defer the sync backport unless a required producer/consumer needs native sync fds and cannot complete synchronously.

| Handoff | Completion required before the next owner proceeds |
| --- | --- |
| HWUI/EGL writer → app BufferQueue → SF | At dequeue, honor the previous release. Finish GPU writes to the queued storage, **including resolves during swap**, before publishing `-1`. A wait after `eglSwapBuffers` returns can be too late: EGL may already have called `queueBuffer`. `glFinish` in SF cannot finish an app context. `libgsl.so` defines timestamp submission/wait routines; `drivers/gpu/msm/{kgsl.c,adreno.c}` and `include/linux/msm_kgsl.h` implement issue-IB, retired timestamp waits and `KGSL_TIMESTAMP_EVENT_GENLOCK`. Normal events release a lock after a wrap-safe retired timestamp check; on owner close `kgsl_cancel_events` invokes callbacks even for pending events. To use a genlock wait as evidence, tie it to the final submitted timestamp and buffer and distinguish retirement from cancellation. Handle timeout, reset and producer death without recycling live storage. |
| SF samples a layer → app may reuse the slot | `GLConsumer::syncForReleaseLocked` can export a real fd with `EGL_ANDROID_native_fence_sync`. The alternative KHR EGL-object path requires `mUseFenceSync`; `SurfaceFlingerConsumer.h` passes **false**. Elsewhere `BufferQueueProducer.cpp` can log an EGL client-wait error/timeout and still hand back the slot. Do not infer protection from `eglCreateSyncKHR` being exported. Prove the final GPU **read** retired before release; use a checked wait in the owning context or hold independent storage until it does. Check actual extensions, `eglGetProcAddress`, acquire/release fds and return values. An advertised but broken fence extension is a blocker. |
| SF renders its framebuffer output → `FramebufferSurface` → `fb_post` | RenderEngine's last write must have completed before the HAL reads/copies. `FramebufferSurface::nextBuffer` releases the previous slot **before** posting the new buffer; `HWComposer::fbPost` ignores the return of `waitForever`; `onFrameAvailable` only logs a post failure. Gate the wait and the ownership transition, not just the return from `post`. Kyle's `fb_compositionComplete` only calls `glFinish` under `ANCIENT_GL`; callback timing and a flush alone prove neither the app writes nor that swap's final blit has retired. |
| Framebuffer HAL → MDP DMA → next writer | For first light allocate the compositor queue targets in GPU-renderable, CPU-readable storage **disjoint** from the fbdev mapping, even with `GRALLOC_USAGE_HW_FB`. Reserve HAL-owned fb pages, acquire the source for read after GPU retirement, check bounds/format and copy each visible row using source stride and `fix.line_length`; convert only a supported visual. Finish cache maintenance and unlock. Serialize post/blank/wake. Issue a checked `FBIOPAN_DISPLAY` on fb0 even for the same offset. The queue slot can be released once reads from it finish; the HAL may overwrite its destination only after the corresponding MDP transfer retires, and no refresher can start another read of it. Pinning two pages or adding a third slot is not a retirement proof. Later direct page posting may remove the copy only with equivalent ownership evidence. |

**Why the existing pan is insufficient.** Kyle `libgralloc/framebuffer.cpp:fb_post` ignores the initial genlock result, posts framebuffer handles with `FBIOPUT_VSCREENINFO`, unlocks the previous handle and can return zero for a non-framebuffer buffer without displaying it. `drivers/video/fbmem.c:fb_set_var` may skip a same-mode change or discard a pan error. An explicit `FBIOPAN_DISPLAY` does enter `fb_pan_display` and propagate the driver's return; the selected **driver** still has these paths:

* `karma_defconfig` selects MDP303 and NT35510 command panels. In `drivers/video/msm/{msm_fb.c,mdp_dma.c,mdp.c}`, `msm_fb_pan_display` → `mdp_dma_pan_update` → `mdp_dma2_update` programs the source and schedules DMA2. Normally `MDP_DMA_P_DONE` with `MIPI_CMD_PANEL` clears `dma2_data.busy` and completes `comp`. This retires the MDP read of that source; it is distinct from KGSL retirement, vsync, a frame counter or the backlight turning on.
* The DMA wait is killable; its result is ignored before disabling the IRQ and possibly completing `pan_comp`. The inner busy/panel-off check can skip the transfer entirely. The software-refresh branch waits up to twice on `pan_comp`, again ignoring interruption, and can schedule later reads. A failed first-splash unblank returns with `msm_fb_pan_sem` still held. A successful ioctl or a visible single frame is not sufficient evidence on any of those paths.
* **Failure contract for an eventual board change:** distinguish never submitted, submitted/in flight, and retired for the specific buffer/transfer. Stop on failed acquire, unblank, skipped submit, wait interruption, timeout or reset. Keep ownership/retirement tracking and IRQ completion live for any possibly in-flight transfer; drain it or quiesce the engine before unlocking/reusing/freeing that storage. Return an error and stop/recover the display queue rather than continuing with `-1`. Balance the pan semaphore on all exits. Disable **and drain** software refresh for the synchronous mode, or account for every refresh read. Returning `-EINTR` while freeing the page, retrying an ambiguous pan, or sleeping one refresh interval cannot do this. This needs an isolated, board-scoped change if the driver cannot meet the contract. No kernel edit in this stage.

### Renderer selection and decision gate

One build-time selector for future device wiring: **`KYLESSOPEN_GRAPHICS=adreno200`** (normal launcher) or **`softpipe`** (diagnostic); reject other values. Use the same value during product parsing, BoardConfig and linker compilation, e.g. a shared device make fragment or product-specific build input. The current boot-diagnostic product has neither selection wired. Use separate clean `OUT_DIR`s and verify installed files/maps; there is no runtime `egl.cfg` switch.

| Selected image | Packages and trade-off |
| --- | --- |
| `adreno200` | Only the six split-driver/companion ELFs at the paths above, Yamato firmware, real STLport, genlock, Kyle allocator and a proven adapter. No combined Mesa driver under either EGL search directory. Target GLES2 RenderEngine and HWUI (ES1 bootanimation is a smaller test). Check compatible window **and pbuffer** configs, native visual, RGBA8888/stencil for HWUI, shader compile/link and image sampling. Measure stalls and the synchronous copy cost before pursuing zero-copy. |
| `softpipe` | Set `BOARD_GPU_DRIVERS := swrast`; package `libGLES_mesa.so` in `system/lib/egl` with `libglapi.so` and software-compatible gralloc/fbdev. Exclude the Adreno userspace family, its shim and linker exception. CM13's [Mesa `android-6.0.1_r81`](https://android.googlesource.com/platform/external/mesa3d/+/android-6.0.1_r81/) is 9.0.3; use Gallium's `ANDROID_BACKEND_NO_DRM`/softpipe, not DRI2 DRM gralloc or GLES1-only `libagl`. Port `src/gallium/state_trackers/egl/android/native_android.cpp` dequeue/queue/cancel and resource lifetimes; check CPU usage/stride, lock/unlock errors in `src/gallium/winsys/sw/android/android_sw_winsys.cpp` and the flush before present (`egl_g3d_api.c`, `sp_flush.c`). Keep refs through imports, cancel unfinished buffers and verify external/2D texture use and the same MDP post contract. Software rendering still competes with launcher work on this one core. |

One visible 480×800 RGBA8888 buffer is 1,536,000 bytes before padding; three take 4,608,000 bytes before app layers, stencil, textures or a private post page. At 60 full-frame copies per second the HAL would read and write about **184 MB/s combined**, apart from GPU and MDP traffic. Measure at the actual panel rate. Textrels can also add private dirty pages per process. Keep HWUI, the 512 MB heap/low-RAM profile and headroom for possible pico GApps; test the base launcher without GApps and measure frame times, PSS, PMEM pressure and LMK before tuning.

**Gates, split by phase.** The **boot-first gate** is deliberately small: the image builds, the kernel boots, a visible frame reaches the panel with SELinux permissive, touch works and ADB authenticates. Only after that do the following proofs apply. The **later proof gate** requires (1) the ARM load group, caller layouts, runtime exports and single-driver image on the build host, (2) fresh EGL/ES2 loads in native and SDK-23 HWUI processes **under enforcing policy**, and (3) repeated physical presentation through GPU and MDP retirement, blank/wake and launcher frame/memory measurements. See the [three proof records](BUILD_RUNBOOK.md#graphics-proof-records). These enforcing and performance proofs do **not** block first light and must not be used to delay the boot sequence. Use softpipe only to isolate an Adreno-specific failure; a shared MDP/ownership failure blocks both. Stay on 6.0.1. Keep later device/extraction, shim, allocator/post and fallback wiring in separately reversible commits after the relevant evidence exists.

**Static validation:** the ELF ledger (`6746913`) was compared by file and binding to the two reports; the bionic patch (`4fd4cba`) passed forward/reverse applicability checks on the three reviewed CM13 files. (The pre-rebase ids `217de01` and `f9054eb` were lost with the deleted root `.git` on 2026-12-13; their trees were verified identical before the loss.) The independent kernel remains at `843ead6e` (six Stage 3 commits above `890f44ee`); all three protected SHA-256 hashes match. No platform build, policy load, flash, graphics, touch, ADB or performance result is claimed.

## Stage 3: KarmaKernel patch series

- The copied kernel checkout is on `cm13-port` at `843ead6e` (tree `69f765c9`, the same tree the older `6037f0eb` named), based on the complete KarmaKernel tree at `890f44ee`. [`kernel-patches/`](kernel-patches/) contains the six ordered `git format-patch` exports. [`KERNEL_PATCHES.md`](KERNEL_PATCHES.md) records provenance, Linux 3.0.101 adaptations, risk and handset tests for each patch.
- Policy versions 27, 28 and 29 land separately, followed by the Android v30 format, AVC, audit and ioctl changes in one patch. The source follows the Marshmallow libsepol encoding; the kernel readback writes the ioctl type byte. The Binder LSM checks are a separate patch and retain the 32-bit protocol 7.
- `karma_defconfig` enables cpusets, memory cgroups, and tmpfs extended attributes for CM13 init. It now uses the bootloader cmdline; the device product supplies `androidboot.selinux=permissive` for userdebug. The three protected source hashes matched after every kernel patch and each step of the scratch-index replay. The Melfas Kyle selections and early suspend remain enabled.
- No new kernel sync core is needed for a **verified synchronous framebuffer path** using `Fence::NO_FENCE`. Stage 4 still needs a usable GLES and framebuffer backend and must verify its buffer/fence behavior. No demonstrated first-launcher syscall gap required a patch: Zygote's mount namespace creation exists in 3.0, while vold's runtime `/proc/<pid>/ns/mnt` and mount-namespace `setns()` are deferred.
- Wi-Fi stays deferred on first boot. The server must rebuild `cfg80211.ko` and `ath6kl_sdio.ko` with the same kernel output, config, release and `Module.symvers`; see the [module rebuild notes](KERNEL_PATCHES.md#wi-fi-module-rebuild-on-the-server). RIL, camera, and hardware audio remain deferred.

Stage 3 validation was static: sequential `git apply --check` and exact tree replay, checkpatch-style review of source hunks, policy/ioctl and Binder cross-reading, Kconfig/defconfig checks, and hash checks. The platform and kernel have not been built or booted.

## Stage 2: first-boot product

The port paths below are relative to `~/kylessopen-cm13`. Device files live under `device/samsung/kylessopen/`.

1. **Product:** `AndroidProducts.mk`, `cm.mk`, `device.mk` and `vendorsetup.sh` register the 32-bit, non-telephony CM mini product. CM13 uses the generic ARMv7/NEON variant on the Cortex-A5 and 32-bit Binder protocol 7. The 480×800 hdpi product supplies the Melfas IDC, CM13-compatible key layouts and `lights.msm7x27a` for LCD/button backlight control.
2. **Ramdisk:** CM13 imports `init.kylessopen.rc` and ueventd reads `ueventd.kylessopen.rc`, keyed by `androidboot.hardware=kylessopen`. The boot fstab mounts system, cache and data, and gives vold the removable SD path. It leaves `/efs`, `/persist` and the other modem partitions unmounted. The debug USB action selects `adb` after persistent properties load; CM13's legacy gadget action starts adbd on `/dev/android_adb`. The product enables RSA authorization with `ro.adb.secure=1`. A new host still needs framework/UI confirmation or an already trusted key.
3. **Recovery:** `TARGET_RECOVERY_FSTAB` installs `recovery/fstab.kylessopen` as `/etc/recovery.fstab`. It describes boot `p8`, recovery `p12`, system `p16`, cache `p17` and data `p25`. Both fstabs provide ext4 and F2FS for cache/data; `encryptable=footer,length=-16384` on both data entries reserves 16 KiB when recovery formats either filesystem. Stock CM13 recovery supplies init and the power/volume key handling. The CM11 script that overwrites `mmcblk0p13` is excluded. No `/misc` mapping is known, so recovery bootloader-message reads/writes fail; recovery entry, interrupted-update behavior, and the partition geometry need handset checks.
4. **SELinux:** `sepolicy/file_contexts` adds labels for raw eMMC paths, zram, KGSL, genlock and PMEM. `BoardConfig.mk` retains v30 and adds `androidboot.selinux=permissive` in `userdebug`. Stage 3 removes the duplicate argument from the baseline `karma_defconfig`. CM13 `user` init ignores a permissive request; `userdebug` init still requires a successful policy load before it selects permissive mode.
5. **Blobs:** `proprietary-files.txt` has two active source-to-destination mappings: the Yamato PFP and PM4 firmware under `system/etc/firmware/`. The vendor include is required by the product. Extract from a provisioned offline copy containing `system/`:

   ```sh
   cd ~/kylessopen-cm13
   device/samsung/kylessopen/extract-files.sh /path/to/offline-kylessopen-dump
   ```

   The scripts publish `vendor/samsung/kylessopen/kylessopen-vendor.mk` with a complete, checksum-named set under `proprietary/`. `setup-makefiles.sh` without arguments regenerates it from the extracted files. The port commits reference the kernel copy and generated vendor files by path; transfer the kernel checkout separately and rerun extraction in the server source tree. The Adreno EGL libraries, stock peripheral HALs, Wi-Fi modules and non-PIE executables are outside the active list.
6. **512 MB RAM:** `device.mk` inherits CM13's `phone-hdpi-512-dalvik-heap.mk` (5 MiB initial heap, 48 MiB growth limit, 128 MiB maximum) and sets `ro.config.low_ram=true`. Init calls `swapon_all` in `post-fs` after `/system` provides `mkswap`. The fstab provisions 128 MiB of LZ4 zram through the existing `disksize` node. CM13 tolerates the old driver's missing `max_comp_streams` node. Swap activation, boot memory, and expanded image sizes need measurement on the server/handset.

### Peripheral startup and PIE replacements

The Android framework, `mediaserver`, platform software codecs, and `audio.primary.default` stay in the first-boot product. `AudioService` needs the AudioFlinger Binder service even with no device audio hardware. CameraService has no device camera HAL to open. The device has no Wi-Fi module-load or supplicant/hostapd init entries. Init stops the stock `ril-daemon` before class startup, and `ro.radio.noril=1` tells CM13 connectivity to ignore mobile networks.

All five stock executables below are ARM `ET_EXEC` with `/system/bin/linker` and fail CM13's PIE check. For each replacement, check `readelf -hW -lW -dW` for ARM ELF32 PIE (`ET_DYN`, interpreter and dependencies), then check symbols, service identity, SELinux labels and the device/socket ABI before adding a disabled-by-default service for subsystem testing.

| Daemon | First boot | Deferred plan |
| --- | --- | --- |
| `rild` | Disabled | Build CM13 `hardware/ril/rild` with its matching `libril`. Compare the two local `libril-qc-1.so`/`libcm.so` pairs against the running CM11 device and select one matching family. Check `RIL_Init`, `RIL_Env` callbacks and Samsung parcel handling with that blob and `rild.libargs=-d /dev/smd0` before enabling telephony. |
| `hostapd` | Deferred | Bring up station mode with CM13 `wpa_supplicant` and KarmaKernel-built `cfg80211`/`ath6kl_sdio` modules first. Build CM13 `external/wpa_supplicant_8/hostapd` with `BOARD_HOSTAPD_DRIVER := NL80211`; verify AP mode and the AR6003 firmware, and port only the ath6kl driver commands the stock firmware actually needs. |
| `qmuxd` | Deferred | Build a PIE server from matching Qualcomm SMD/QMI userspace source if available, or use a verified compatible PIE set with its `libqmi` and `libdiag`. Check the radio/audio/Bluetooth `qmux_connect_socket` protocol and `/dev/smdcntl*` transport used by the CM11 clients before testing RIL. |
| `netmgrd` | Deferred | Use a PIE Qualcomm data-stack build matched to the chosen `libqmi` and `libnetmgr`, or its compatible PIE vendor set. Verify rmnet control channels and reconcile routing with CM13 netd. Add it for mobile-data testing after basic RIL works. |
| `rmt_storage` | Deferred | Use a 32-bit PIE daemon targeting KarmaKernel's `/dev/rmt_storage`, matching `RMT_STORAGE_SHRD_MEM_PARAM`, `RMT_STORAGE_WAIT_FOR_REQ`, `RMT_STORAGE_SEND_STATUS` and the shared-memory layout in `include/linux/rmt_storage_client.h`. Modern UIO/QMI-only daemons do not implement that ABI. Verify the stock `p10`/`p11` mapping and exercise bounded I/O on partition images before any modem storage writes. |

The supplied trees have no confirmed compatible PIE `qmuxd`, `netmgrd` or `rmt_storage` replacements. Those services remain deferred if matching sources or binaries cannot be obtained.

### SELinux v26 vs. v30

The CM13 manifest pins `external/selinux` to `android-6.0.1_r81`; CM13 sepolicy invokes that `checkpolicy -M -c $(POLICYVERS)` for both boot and recovery. The KarmaKernel baseline capped the supported format at v26; the Stage 3 series raises it to the Android v30 format. Policy load happens before init changes enforcing state, so both ramdisks need a compatible kernel even in permissive mode.

| Format added | What v26 loses and the consequence |
| --- | --- |
| 27 | Per-class default user, role and MLS range fields are omitted by the writer. Where used, new-object labeling follows the older fallback behavior. The checked CM13 platform policy has no explicit class defaults. |
| 28 | Per-class default type is omitted, so explicit default-type inheritance, if introduced, would also change. |
| 29 | Constraint type-name/type-set metadata is omitted; the writer still emits the ordinary constraint expressions and expanded name bitmaps. Review any policy-analysis or round-trip use that needs the original attribute names. |
| 30 | The Marshmallow writer **rejects** `AVTAB_OP` entries for `<30`. CM13 uses per-command socket ioctl rules in `domain.te`, `shell.te`, `isolated_app.te` and `untrusted_app.te`; changing `POLICYVERS` to 26 alone fails policy generation. Removing those rules leaves ordinary class-wide `ioctl` allows where present, losing the SELinux command filter for operations such as MAC-address lookup and private socket ioctls. Removing the underlying allows instead can break legitimate networking or socket operations. |

**Decision:** Keep v30. Stage 3 uses `android-msm-hammerhead-3.4-marshmallow-mr3` as the SELinux reference. Android's v30 AV table encodes `OPNUM`/`OPTYPE` and one byte before the bitmap; mainline Linux v4.4 v30 encodes xperms with both a discriminator and driver byte. Either policy version still needs Binder LSM hooks and tmpfs xattrs for enforcement and labeling. Consider v26 only as an isolated diagnostic with an audited reduced policy that compiles for both boot and recovery, with the ioctl coverage loss recorded.

## Stage 1 recon: CM11 device tree, partitions, and recovery

- `device/BoardConfig.mk` declares 32-bit `arm`, `armeabi-v7a`/`armeabi`, Cortex-A5, NEON, `msm7x27a`, and Adreno 200. The current flags use the ARM softfp calling convention. Boot parameters are `androidboot.hardware=kylessopen`, base `0x00200000`, page size `4096`, and flash block size `131072` (128 KiB). The target kernel path is `kernel/samsung/kylessopen`. The board declares Download Mode and no misc partition.
- `device/AndroidProducts.mk` lists `kylessopen.mk` (`full_kylessopen`); `cm.mk` inherits it and CM's full phone product (`cm_kylessopen`). `vendorsetup.sh` adds `cm_kylessopen-userdebug`. `kylessopen.mk` copies the entire `ramdisk/` and `prebuilt/system/` and requests HALs from outside these checkouts. There is no local CM dependency manifest, device sepolicy, or extraction script. `setup-makefiles.sh` only generates vendor makefiles.
- The current overlays cover storage, physical keys, brightness, tethering, telephony, and power. The product selects 480×800, hdpi (240 dpi), RGB565 boot animation, the 512 MB Dalvik heap profile, and `ro.config.low_ram=true`. `system.prop` has old Dalvik dexopt/JIT and CM11 zram/KSM switches. Use CM13 ART settings and measure boot RAM and image size. The 1200 MiB `/system` limit applies to the expanded filesystem image, not the ZIP or sparse file size.

| Mount or role | Device in `device/ramdisk/fstab.qcom` | Filesystem | Declared bytes (MiB) |
| --- | --- | --- | ---: |
| Boot | `/dev/block/mmcblk0p8` | raw eMMC | 12,582,912 (12) |
| Recovery | `/dev/block/mmcblk0p12` | raw eMMC | 12,582,912 (12) |
| `/system` | `/dev/block/mmcblk0p16` | ext4, mounted read-only | 1,258,291,200 (1200) |
| `/cache` | `/dev/block/mmcblk0p17` | ext4 or F2FS | Not declared |
| `/data` | `/dev/block/mmcblk0p25` | ext4 or F2FS, `encryptable=footer`; ext4 entry reserves 16 KiB | 1,946,804,224 (1856.62) |
| `/efs` | `/dev/block/mmcblk0p19` | ext4 | Not declared |
| `/persist` | `/dev/block/mmcblk0p11` | ext4 | Not declared |
| `/hidden` | `/dev/block/mmcblk0p22` | ext4, commented out | Not declared |

The removable SD is `msm_sdcc.1/mmc_host/mmc1` (`sdcard0`); USB mass storage is on the `msm_hsusb_host.0/usb1` path (`usbdisk0`). The swap row is `/dev/block/zram0`, `zramsize=134217720` (about 128 MiB). No PIT or boot image is present in the supplied trees to corroborate this layout or the boot header.

Recovery is set to reuse the CM11 `fstab.qcom`, with a custom CWM init/key mapping and an old `msm_hsusb` UMS LUN path. `recovery/init.rc` waits for extra eMMC partitions and invokes `check_emmc_checksum`. `recovery/postrecoveryboot.sh` overwrites the first 4 MiB of `mmcblk0p13` (named SysScope in `ueventd.qcom.rc`); exclude that hook from the port. `init.qcom.rc` passes `mmcblk0p10` and `mmcblk0p11` to `rmt_storage`, so `/persist` is also part of the source modem configuration. Verify the partition map on the handset before flashing.

## Ramdisk recon

| CM11 file | Purpose and CM13 gaps |
| --- | --- |
| `ramdisk/init.qcom.rc` | Mounts partitions, sets up old `/mnt/shell/emulated` and FUSE services, calls zram activation, applies device permissions, and declares modem, Wi-Fi and charging services. CM13 imports `/init.${ro.hardware}.rc`, so `androidboot.hardware=kylessopen` needs `/init.kylessopen.rc` or an explicit import. Use CM13 vold's storage layout and remove the legacy storage exports, duplicate FUSE services, and `storage_list.xml`. Keep `mount_all` and `swapon_all` on explicit `/fstab...` paths. Use documented `exec -- /absolute/path ...` syntax where needed. Check `chown 755 /persist`: it sets owner UID 755 rather than setting mode bits. The `compat.ko` it tries to load is absent. |
| `ramdisk/ueventd.qcom.rc` | Rules for Binder/ashmem, input, framebuffer, KGSL, PMEM, genlock, camera, SMD/RPC, audio, sensors and USB. CM13 ueventd looks for `/ueventd.kylessopen.rc`. Carry over the device-specific rules and review them against CM13 file labels and groups. A rule for `/dev/ion` does not enable ION in the kernel. |
| `ramdisk/init.qcom.usb.rc` | Samsung VID `04e8`, legacy `android_usb/android0` gadget and MTP/PTP/RNDIS/UMS/ADB triggers. The `sleep` on line 120 is absent from checked CM13 init keywords. CM13 adbd still has an `/dev/android_adb` path when FunctionFS endpoints are absent; match the CM13 USB triggers to the KarmaKernel gadget before considering a FunctionFS backport. |
| `ramdisk/init.qcom.bt.rc` | Runs `init.bt.sh` for `/dev/ttyHS0` (BCSP), listens for `bluetoothd`, and imports `init.bluetooth.rc` (absent locally). This is BlueZ-era service wiring, including a non-PIE `bccmd`; defer Bluetooth until the CM13 Bluetooth/HCI path is selected. |
| `ramdisk/lpm.rc`, `recovery/init.rc` | Separate charger/recovery init logic with old environment, executables, and USB details. Charger init mounts `/data` as ext4 directly and refers to kernel `/dev/log/*`; use CM13's charger/logging defaults for bring-up. `playlpm`/`lpmkey` from stock are non-PIE. The main rc invokes `/system/bin/charging_mode` for `lpmkey`, a different path from the shipped blob. Adapt recovery on top of CM13's own recovery init. |

## HAL and binary ABI recon

`readelf`/`nm` inspected 112 local ELFs across `device/prebuilt/system` and `vendor/proprietary`. All are little-endian ELF32 ARM EABI5; the recorded CPU architecture is ARMv7 except ARMv5TE `libaudioeq.so` and `libQmageDecoder.so`. No hard-float argument tag or path-qualified `DT_NEEDED` entry was found. There are 99 `.so` files, with `DT_TEXTREL` in 94 (counts include duplicates). All 11 prebuilt files under `bin/` are dynamically linked `ET_EXEC` with `/system/bin/linker`. The remaining two ELFs are Wi-Fi kernel modules.

| Subsystem | CM11 implementation and dependencies | CM13 implications |
| --- | --- | --- |
| Gralloc / HWC | `gralloc.msm7x27a` and `hwcomposer.msm7x27a` requested with `TARGET_QCOM_DISPLAY_VARIANT := legacy`, `TARGET_NO_HW_VSYNC := true`. Their sources/binaries aren't local. Board kernel uses KGSL, MDP 3.03, framebuffer, PMEM and genlock. | The checked default CM13 Qualcomm display makefile has no msm7x27a target. Need matching legacy gralloc/framebuffer support or a port. CM13 SurfaceFlinger still accepts HWC 1.0 if the header version matches and has a framebuffer path; verify the buffer/fence contract. The device copy of `msm_mdp.h` adds vsync/metadata ioctl declarations absent from KarmaKernel's header. Check driver support before using them. |
| Copybit / EGL | Requested `copybit.msm7x27a` and `libtilerenderer` are external. The local Adreno 200 suite includes `libEGL_adreno200.so`, GLES 1/2, `eglsubAndroid.so`, `libgsl.so`, `libsc-a2xx.so`, `libC2D2.so`, `libc2d2_z180.so`, and Yamato firmware. `libgsl` references `/dev/kgsl-3d0` and the 2D nodes. `libC2D2` references the Z180 backend. | The loader still recognizes `_adreno200.so` names, though it doesn't read `egl.cfg`. `libEGL_adreno200.so` contains hardcoded `/system/lib/egl/...` paths. `eglsubAndroid.so` needs `libgenlock.so`, `libui.so`, `libgui.so`, and `libEGL_adreno200.so`. It imports `eglGetCurrentThreadState`, `genlock_lock_buffer`, `genlock_unlock_buffer`, `genlock_write_to_read`, and the old `SurfaceComposerClient::getDisplayInfo(int, DisplayInfo*)`. The last is absent in the checked CM13 `libgui` source. GLES2 and the shader compiler also need STLport. Check dependencies and handles before shimming, and keep both the PMEM/genlock path and the `/dev/ion` references in mind. |
| Camera | `vendor/proprietary/lib/hw/camera.msm7x27a.so` has SONAME `camera.msm7627a.so` and exports `HMI` and `HAL_openCameraHardware`. It needs `libcamera_client.so`, `libbinder.so`, `libui.so`, `libgenlock.so`, `libstlport.so`, `libmmjpeg.so`, `libmmipl.so` and `libsecnativefeature.so`. `liboemcamera.so` is loaded by name and uses `/dev/msm_camera/*` and `/dev/pmem_adsp`. | The HAL imports `MemoryHeapPmem`, `VectorImpl::finish_vector()` and `reservedVectorImpl*()`, and vendor `CameraParameters` fields like `HDR_ENABLE` and `MCE_ENABLE`. CM13 still has a `BOARD_NEEDS_MEMORYHEAPPMEM` build path; that alone won't resolve the private C++ ABI, genlock, or PMEM buffer layout. Defer camera and stock OMX on the first boot. |
| Audio | Local `device/libaudio/` builds `audio.primary.msm7x27a` (device API 2.0) and `audio_policy.msm7x27a`. It uses `/dev/msm_snd`, `/dev/msm_pcm_*`, `libaudiohw_legacy`, `libaudiopolicy_legacy`, and loads `libaudioeq.so:audioeq_calccoefs` for EQ. The enabled tunneled LPA code opens `/dev/ion`. | CM13 still accepts device API 2.0; its legacy policy path is conditional on `USE_LEGACY_AUDIO_POLICY=1`. Check the HAL and policy callback signatures and private headers. Start audio bring-up with plain PCM; assess LPA separately. |
| RIL | `system.prop` selects `/system/lib/libril-qc-1.so` with `-d /dev/smd0`. This and the alternate `libril-qc-qmi-1.so` export `RIL_Init`. The blobs need `libril`, QMI, diag and Qualcomm RPC/data libraries. The stock `rild` imports `RIL_register`, `RIL_onUnsolicitedResponse2`, `RIL_setMaxNumClients` and `RIL_setRilSocketName`; there is also `ril/SamsungRIL.java`, with no local build/selection rule found. | The non-PIE `rild`, `qmuxd`, `netmgrd` and `rmt_storage` can't simply be copied into CM13 and run under its linker. Select a source-built daemon path and check the Samsung/Qualcomm parcel contract and library versions before enabling telephony. |
| Sensors | `sensors.default.so` exports `HMI` and imports `AlpsSensorProject::CCalcAzimuth` functions from `libacdapi_azi.so`. It references `/dev/alps_io`, `/dev/input`, and `calib.dat`, `param.dat`, `sensors.dat` in `/system/etc`. | Check the old HAL struct/API version, text relocations, and calibration writes. The CM11 chmods on read-only `/system` aren't a persistent writable calibration setup. |
| Lights | `device/liblights/lights.c` builds `lights.msm7x27a` against `liblog`. It uses the LCD/button brightness nodes under `/sys/class/leds` and the backlight-notification sysfs nodes. | Local source is available. Check which sysfs nodes are registered on the board and label their access. |
| GPS | `gps.msm7x27a` and `libloc_api-rpc` requested; `BOARD_VENDOR_QCOM_GPS_LOC_API_AMSS_VERSION := 50000`. The HAL isn't in the supplied trees. `liboncrpc.so` and `libnv.so` are mapped for runtime and link time; `liboncrpc` imports `ioctl` and relies on the kernel RPC stack. | Locate a compatible RPC loc-api source before enabling GPS. The included modem libraries alone don't supply the HAL. |
| Wi-Fi / OMX | AR6003 hw2.1.1 firmware is present (`bdata.bin`, `fw-4.bin`, `athtcmd_ram.bin`). Bundled `ath6kl_sdio.ko` depends on `cfg80211.ko`; both advertise `3.0.8-1230914` with `modversions`. The legacy OMX set uses `libmm-adspsvc`, private Binder symbols, and in e.g. `libOmxH264Dec.so`, PMEM and genlock. | Rebuild Wi-Fi modules with KarmaKernel; replace non-PIE `hostapd` with a source build and check the nl80211 glue and firmware path. Prefer platform software codecs for the first milestone. |

**Packaging findings:** All 110 entries in `device/proprietary-files.txt` exist in `vendor/proprietary`, but the list omits stock `rild` (already in the vendor makefile), some RIL libraries, `hci_qcomm_init` and the Wi-Fi modules. GPU bins/libs come from the device prebuilts. Both makefile paths claim the same five system destinations: `/system/bin/rild`, `libcm.so`, `libril-qc-1.so`, `libril-qc-qmi-1.so`, and `libril-qcril-hook-oem.so`. The `libcm.so` and `libril-qc-1.so` copies differ byte for byte; the other three pairs are identical. Keep exactly one explicit provider per destination after determining the CM11 runtime pair. `libgenlock.so` and `libstlport.so` have no local ELF provider; `libfmradio_jni.so` also names a missing `libsynergy_com.so`. Platform library names in `DT_NEEDED` don't establish that the old imports resolve.

**Linker findings:** CM13 rejects these non-PIE executables, as does AOSP 5.1. CM13 also rejects 32-bit text relocations for app targets above SDK 22, with an exception for the linker's native/platform default target. That exception matters for native services, and a successful SurfaceFlinger load would not establish that HWUI can load the same EGL libraries in target-23 apps. AOSP 5.1 warns about 32-bit text relocations and still processes them. Symbol shims don't fix either the ELF executable type or the relocation policy.

## KarmaKernel baseline gaps and patch priorities

| Area | Baseline source/defconfig evidence | Implication for 6.0 |
| --- | --- | --- |
| Binder / ashmem | `CONFIG_ANDROID_BINDER_IPC=y`, `CONFIG_ASHMEM=y`; sources in `drivers/staging/android/binder.c` and `mm/ashmem.c`. The kernel Binder protocol is 7; CM13 builds 32-bit Binder with protocol 7 when `TARGET_USES_64_BIT_BINDER` is unset. | Keep the 32-bit ABI. Check Binder transactions and ashmem before replacing either driver. The old Binder driver has no SELinux Binder hooks; add compatible hooks for a policy that mediates Binder. |
| SELinux | SELinux, audit, and ext4/F2FS security xattrs are enabled. `security/selinux/include/security.h` and `ss/policydb.c` cap the policy format at **26**. `CONFIG_TMPFS_XATTR` is off. | CM13 defaults to **30** and init requires the policy to load even in permissive mode. Resolve the policy version before first boot: backport the needed policy/kernel support, or use a v26 build only if the selected policy and toolchain can express it. Validate tmpfs labels. For bring-up use permissive in `userdebug`; for tightening add file/service/property labels, restorecon and least-privilege rules based on AVCs. |
| Sync / fence | PMEM, KGSL and the genlock misc device are enabled; ION is off. `include/linux/sync.h` and KGSL sync client code are present, but no Android sync core, `CONFIG_SYNC`/`CONFIG_SW_SYNC` definitions, or linked `kgsl_sync.o` in the GPU Makefile. | A HAL that produces native sync fences needs a matching classic Android sync implementation and real fence integration. Preserve genlock for the legacy blobs and verify whether a synchronous framebuffer path can operate without fence FDs before doing a broad graphics backport. |
| Cgroups / RAM | Cgroups v1 with CPU scheduler, CPU accounting, freezer and device controllers. `CONFIG_CPUSETS` is off; `CONFIG_CGROUP_MEM_RES_CTLR` and its swap extension are commented out. In-kernel LMK, ext4, F2FS, FUSE, swap, LZ4 zram and `xt_qtaguid` are present. | CM13 init mounts and populates `/dev/cpuset` and tries to mount memory cgroups. Enable CPUSETS for the stock CM13 layout. Evaluate memcg and its memory overhead separately for a 512 MB product. Initial zram can use the existing `disksize` sysfs path and CM13 `swapon_all`; the old driver has no `max_comp_streams` sysfs node. |
| ARM syscalls / storage | ARM syscall table includes `futex`, `fallocate`, `pipe2`, `accept4`, `eventfd2`, `prlimit64`, `syncfs` and `setns`. It lacks e.g. `process_vm_readv` (a CM13 bionic wrapper), `getrandom`, `memfd_create` and seccomp filtering. Core mount namespace copying exists; `fs/proc/namespaces.c` exposes no `ns/mnt` entry. | CM13 vold expects `/proc/<pid>/ns/mnt` for runtime permission remounts; this needs mount-namespace fd support even though there is a `setns` syscall entry. CM13 zygote also uses `unshare(CLONE_NEWNS)`. Triage actual callers and fallbacks before picking syscall backports. No blanket syscall upgrade is established for launcher boot. |
| Debug / USB | `CONFIG_ANDROID_RAM_CONSOLE=y` and the driver can create `/proc/last_kmsg` when it has a prior log. `CONFIG_USB_G_ANDROID=y` includes old `f_adb.c`; standalone `CONFIG_USB_FUNCTIONFS` is off. | Confirm there is reserved RAM and a working `last_kmsg` path on this board. Test the legacy gadget with CM13 adbd and matched init triggers first. |

## Static checks and references

- Stage 2 checked the product registration, explicit copy paths and unique destinations, boot/recovery fstab mappings and flags, init commands and trigger order, key layout labels, overlay XML, and SELinux context types against CM13 source. Both firmware files match their CM11 sources. Offline extraction checks covered repeat generation, a missing input, duplicate destinations, and concurrent runs. No build, `repo sync`, flash, or handset test was run.
- SELinux references: [CM13 manifest](https://github.com/LineageOS/android/blob/cm-13.0/default.xml), [Marshmallow libsepol writer](https://android.googlesource.com/platform/external/selinux/+/android-6.0.1_r81/libsepol/src/write.c), [Android Marshmallow AV table](https://android.googlesource.com/kernel/msm/+/refs/heads/android-msm-hammerhead-3.4-marshmallow-mr3/security/selinux/ss/avtab.h), and [mainline Linux v4.4 AV table](https://github.com/torvalds/linux/blob/v4.4/security/selinux/ss/avtab.h).
- Checked ELF headers, dynamic dependencies and selected symbols with `readelf`, `nm`, `c++filt` and `strings`, including `readelf -p .modinfo` for the Wi-Fi modules. Example: `nm -D --undefined-only device/prebuilt/system/lib/egl/eglsubAndroid.so | c++filt` from the original workspace.
- Checked shell syntax with `sh -n`/`bash -n`, all eight device overlay XML files for well-formedness, the five fstab fields, init keywords against CM13, and selected defconfig settings against their Kconfig definitions and drivers. These are source checks, not a Kconfig-generated `.config`, an init boot log, or an Android build.
- Stage 1 branch comparisons used individual source files (about 1.4 MB in total). See CM13 [init and ueventd](https://github.com/LineageOS/android_system_core/tree/cm-13.0/init), [root init.rc](https://github.com/LineageOS/android_system_core/blob/cm-13.0/rootdir/init.rc), [fs_mgr](https://github.com/LineageOS/android_system_core/tree/cm-13.0/fs_mgr), [Binder build](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/libs/binder/Android.mk), [vold](https://github.com/LineageOS/android_system_vold/blob/cm-13.0/VolumeManager.cpp), and [policy build](https://github.com/LineageOS/android_external_sepolicy/blob/cm-13.0/Android.mk).
- Graphics and loader references: CM13 [EGL loader](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/opengl/libs/EGL/Loader.cpp), [SurfaceComposerClient](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/libs/gui/SurfaceComposerClient.cpp), [HWComposer](https://github.com/LineageOS/android_frameworks_native/blob/cm-13.0/services/surfaceflinger/DisplayHardware/HWComposer.cpp), and [bionic linker](https://github.com/LineageOS/android_bionic/blob/cm-13.0/linker/linker.cpp). For comparison: CM12.1 [SurfaceComposerClient](https://github.com/LineageOS/android_frameworks_native/blob/cm-12.1/libs/gui/SurfaceComposerClient.cpp), [policy build](https://github.com/LineageOS/android_external_sepolicy/blob/cm-12.1/Android.mk), and AOSP [5.1.1 linker](https://android.googlesource.com/platform/bionic/+/android-5.1.1_r38/linker/linker.cpp).

## Camera bring-up (2026-12-14)

The stock ICS camera userspace is the only viable path on this SoC, so the HAL
was made loadable instead of rewritten. Runtime status: **awaiting the first
flash/test**.

### Root causes found

- **CameraService could not load any module.** `camera.msm7x27a.so` exports
  `HMI`, but the symbol points at an all-zero `hw_module_t` in `.data`.
  libhardware does `strcmp(id, hmi->id)` and faults/returns `-ENOENT`. A fully
  initialised copy exists at `0x26020` (tag `HWMT`, api `0x0100`, id `camera`,
  name `Qcamera`, author `Qcom`, methods `0x26c48`), and the real function
  pointers sit at `0x26c40`/`0x26c44`/`0x26c48`.
- **The blob's libcamera_client ABI is older than CM13's.** The HAL imports
  `VectorImpl`/`SortedVectorImpl` reserved virtual slots, the long-offset
  `MemoryBase` constructor, `MemoryHeapPmem`, and vendor `CameraParameters`
  keys (`HDR_ENABLE`, `MCE_ENABLE`, …) that CM13 no longer exports.
- **PMEM is group-only on CM13.** `/dev/pmem` is `system:graphics 0660`, but
  mediaserver's supplementary groups are `audio camera …` without `graphics`.
  The legacy PMEM heap therefore could not open `/dev/pmem`.
- **The 3.2 MP cap is a table entry, not a sensor limit.** The generic
  picture-size list in `liboemcamera.so` contains `2592x1944`, which exceeds
  the S5K4ECGX maximum. The HAL filters the list against the sensor maximum,
  leaving `2048x1536` as the largest usable size.

### Fixes

- `libcamsh.so` (device `libshims/camera`) provides the empty ABI symbols, the
  long-offset `MemoryBase` constructor and `MemoryHeapPmem`, plus a valid
  `HMI` that forwards to the real blob entry points. The blob's unused
  `libexpat.so` NEEDED slot is rewritten to `libcamsh.so`, and its `HMI`
  dynstr name is changed to `ZMI` so libhardware falls through to the shim.
- `include/camera/CameraParametersExtra.h` adds the 86 vendor keys and 6
  methods through `TARGET_SPECIFIC_HEADER_PATH`.
- `tools/patch_camera_blobs.py` makes both blob patches reproducible. The
  `2592x1944` entry is replaced with `2560x1920`, the sensor's real 5 MP size.
- Device init creates `/data/misc/camera`; ueventd opens the PMEM heaps and
  gives the msm camera nodes to the `camera` group; `/dev/msm_camera` is
  labelled `camera_device` for a future enforcing policy.

### Validation plan

Flash `kylessopen-camera-t13.zip` then `kylessopen-camboot-t13.zip`. After
boot, `dumpsys media.camera` must list two devices and no “Could not load
camera HAL module” line. Opening the camera should produce
`/dev/msm_camera/*` opens from `mediaserver`, and the size selector should
offer `2560x1920`. Collect `logcat -b all -d` and
`dumpsys media.camera` before and after opening the app.

## Encryption and rapid-tap crash fixes (2026-12-14)

### dm-crypt table format (data encryption failure)

Qualcomm's HW-FDE commit changed `load_crypto_mapping_table()` in
`system/vold/cryptfs.c` to always emit six dm-crypt fields. This 3.0 kernel's
`crypt_ctr()` accepts exactly five, so every software-FDE table load failed
with `crypt: Not enough arguments`. The 2026-12-13 attempt only wrote the
crypto footer; `/data` stayed plaintext. `system-patches/0001` restores the
five-field table for software `crypt` and keeps the sixth field only for
Qualcomm's `req-crypt`.

### Legacy fence wait and EGL_BAD_ALLOC (rapid double-tap crashes)

The 3.0 kernel has no Android sync driver. When the CM11 Adreno 200 EGL blob
resizes a window during fast app switches, the deprecated
`ANativeWindow::dequeueBuffer` path calls `Fence::waitForever()`, whose
`SYNC_IOC_WAIT` ioctl returns `ENOSYS`. The blob reports
`dequeue native buffer fail: Function not implemented` and then
`eglSurfaceResize: EGL_BAD_ALLOC`. `EglManager::swapBuffers()` treated every
error except `EGL_BAD_SURFACE` as fatal and aborted the app.

Two fixes:

* `frameworks-patches/0002` lets the deprecated dequeue continue when the
  fence wait is unsupported (`ENOSYS`/`ENOTTY`); the legacy PMEM/genlock path
  still serializes buffer access.
* `frameworks-patches/0003` makes `EGL_BAD_ALLOC` recoverable in
  `EglManager::swapBuffers()`, matching `EGL_BAD_SURFACE`. `CanvasContext`
  then drops and reallocates the surface instead of aborting.

### Recovery packages

* `kylessopen-unencrypt-data-t14.zip` (TWRP): verifies and backs up the 16 KiB
  crypto footer, then zeroes it. It does not format `/data`, `/boot` or
  `/recovery`.
* `kylessopen-system-t14.zip` (TWRP): installs the rebuilt `vold`, `libgui`
  and `libhwui`.

### Notification/QS panel background (low-RAM)

With `ro.config.low_ram=true`, `PhoneStatusBar` replaced the panel background
with the opaque `notification_panel_solid_background`, so the pulled-down
shade was a flat block instead of the dimmed wallpaper the `ScrimController`
normally produces. `frameworks-patches/0001` now keeps the panel transparent
in every bar state; only the ScrimController gradient dims the wallpaper.
This extends the earlier keyguard-only fix to the notification and Quick
Settings shade.

### RIL build dependency (libril.so)

The stock `rild` blob links against `libril.so`, and CM's `libreference-ril`
(always in `base.mk`) links it too.  The vendor blob set only ships
`libril-qc-*.so` (the QMI/QCRIL implementation), not `libril.so`.  Setting
`BOARD_PROVIDES_LIBRIL := true` therefore skipped AOSP's `hardware/ril/libril`
and left the build with no rule for `libril_intermediates/export_includes`.
It is now `false`, so AOSP `libril.so` is built and installed, matching the
stock `rild`.
