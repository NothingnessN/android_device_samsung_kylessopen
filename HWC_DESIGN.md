# GT-S7560 HWC feasibility decision

**Interim decision: no HWC implementation is approved by the available evidence.** This is not option C: MDP3.03 and `MSMFB_BLIT` exist in the kernel source, so the evidence does not support concluding that HWC cannot help. Option A remains plausible but requires a source/API/ioctl/fence audit before it can be selected and implemented. Option B's framebuffer-only form would not offload GLES composition, and its optional copybit path has the same unproven retirement requirements. The requested final A/B/C selection and module implementation remain open. Confidence that a HWC could be made to work: **medium**. Confidence that it would improve launcher frame times: **low**. No ROM or kernel build, phone test, flash, or reboot was done for this review.

Status labels used below: **VERIFIED** means checked directly in the named source tree or recorded test artifact; **TEMPORARILY VERIFIED** means a result on the prior installed build only; **SOURCE-ONLY** means a source inspection or change, not a built/runtime result; **NOT TESTED** means no evidence is available.

## Evidence

### Device and CM11 reference

- **VERIFIED (reference source):** KylessPAC `android_device_samsung_kylessopen` commit `666fc991859d2e119d021d88fd8454b8f4e82fcd` sets `TARGET_QCOM_DISPLAY_VARIANT := legacy`, `TARGET_NO_HW_VSYNC := true`, `BOARD_USE_MHEAP_SCREENSHOT := true`, and `USE_OPENGL_RENDERER := true` in `BoardConfig.mk`. Its `kylessopen.mk` requests `copybit.msm7x27a`, `gralloc.msm7x27a`, `hwcomposer.msm7x27a`, and `libtilerenderer`. Its product enables `ro.config.low_ram=true`.
- **SOURCE-ONLY (reference build inputs, not binary provenance):** the device makefile requests those modules; the repository snapshot does not by itself prove which exact source revision or binaries the CM11 vendor build emitted. The present workspace's CM13 device tree has an adapted PMEM/ashmem gralloc and genlock, but `display-legacy/Android.mk` explicitly excludes HWC, copybit, overlay, and tilerenderer.
- **VERIFIED (current port source):** `BoardConfig.mk` keeps `TARGET_USES_ION := false`, `TARGET_QCOM_DISPLAY_VARIANT := legacy`, and `TARGET_NO_HW_VSYNC := true`. The existing `device.mk` packages `gralloc.msm7x27a`, `libmemalloc`, and `libgenlock`; it does not package HWC/copybit/overlay. The CM11 reference uses the same display-variant and no-hardware-vsync selections.
- **TEMPORARILY VERIFIED (installed baseline, per `VALIDATION_2026-12-17.md`):** SurfaceFlinger reported Adreno 200 GLES2, a 60 Hz display configuration, three 480×800 framebuffers, and no HWC module. The 120-frame samples reported roughly 60–85 ms medians depending on run. These observations do not establish that missing HWC caused the lag.

### SurfaceFlinger contract in this CM13 tree

- **VERIFIED (source):** `frameworks/native/services/surfaceflinger/DisplayHardware/HWComposer.cpp` accepts API versions from HWC 1.0 through the maximum version encoded by this tree's `HWC_HEADER_VERSION` (1.5). It rejects a mismatched/out-of-range header. HWC 1.0 is supported as a single-display interface; 1.1 adds framebuffer-target and physical-display handling; 1.3 adds virtual displays; 1.4 adds power/configuration callbacks; and 1.5 adds newer display attributes.
- **VERIFIED (source):** HWC 1.0 `prepare()` receives one non-null display list and chooses each layer's composition type. `set()` receives the EGL display and draw surface and replaces `eglSwapBuffers()`. A correct framebuffer-only HWC must perform that swap exactly once. API 1.0 has no framebuffer-target layer and does not require `getDisplayConfigs()` or `getDisplayAttributes()`.
- **VERIFIED (source):** `registerProcs()` is optional in SurfaceFlinger but, when supplied, receives `invalidate` and `vsync`; `hotplug` is null for API 1.0. HWC callbacks must not be invoked from inside registration. A module claiming hardware vsync must implement `eventControl()` and timestamp callbacks correctly. Keeping `TARGET_NO_HW_VSYNC=true` requires preserving SurfaceFlinger's software-vsync thread instead of claiming unsupported hardware vsync.
- **VERIFIED (source):** HWC 1.0 still needs `blank()` for power transitions if it takes responsibility for the display. In CM13, no HWC leaves `setPowerMode()` as a no-op; with a HWC older than 1.4 SurfaceFlinger calls `blank()`. A module that returns success without actually blanking/unblanking is not correct.
- **VERIFIED (source):** HWC 1.1+ adds acquire/release/retire fence semantics and framebuffer-target handling; HWC 1.3+ receives virtual display lists. CM13 obtains release/retire fence fds from the list. Advertising these versions without the matching kernel sync/fence implementation is unsafe. This design does not advertise 1.1+.

### Available display and memory paths

- **VERIFIED (kernel source):** KarmaKernel `karma_defconfig` selects `CONFIG_FB_MSM_MDP303=y`, `CONFIG_ANDROID_PMEM=y`, and `CONFIG_GENLOCK=y`; `CONFIG_FB_MSM_MDP40` and `CONFIG_ION` are disabled. This is MDP3.03, not MDP4.
- **VERIFIED (kernel source):** `drivers/video/msm/msm_fb.c` handles `MSMFB_BLIT` via `msmfb_blit()` and, when overlay support is selected, dispatches `MSMFB_OVERLAY_{GET,SET,UNSET,PLAY,...}` ioctls. `include/linux/msm_mdp.h` declares the legacy blit/overlay ioctl ABI. These facts prove ioctl handlers exist in source; they do not prove every operation is enabled by the actual panel configuration or safe for HWC use.
- **VERIFIED (kernel source):** MDP DMA2 pan schedules the panel transfer and waits on a completion; the MDP interrupt path handles `MDP_DMA_P_DONE`. Its wait is killable and the return is ignored before IRQ disable. Panel-off/busy cases can skip a transfer. Thus a successful framebuffer ioctl is not, by itself, proof that a particular source buffer is no longer being read.
- **SOURCE-ONLY (current port):** `display-legacy/libgralloc/framebuffer.cpp::fb_post()` locks a framebuffer handle using genlock, updates the framebuffer offset and posts via `FBIOPUT_VSCREENINFO`, then unlocks the prior buffer. It ignores the first genlock result, does not check MDP retirement, and its zero return can mean a non-framebuffer buffer was not displayed. The code is already identified in `PORTING_NOTES.md` as needing checked ownership/retirement work.
- **VERIFIED (kernel config and reference ABI):** PMEM and genlock are available, while Android sync/ION support is not selected. `MSMFB_BLIT` is evidence of a kernel blit interface, not evidence that the CAF copybit module's formats, completion, acquire/release ownership, or fences match this port. No copybit implementation is currently wired.
- **NOT TESTED:** actual MDP overlay/blit support and latency on the GT-S7560 panel, completion behavior for every failure path, tearing, extra queue memory, camera/video interactions, and display power transitions with an HWC.

## Options considered

| Option | Assessment |
| --- | --- |
| **A. Adapt CAF msm7x27a HWC + copybit** | Closest to the CM11 product configuration and uses the legacy HWC 1.0 path. However, the CM13-Y300 CAF tree is ION/sync-era and is not a drop-in match. Porting the legacy implementation requires auditing each ioctl, pixel format, MDP3 block, genlock handoff, `set()` swap, and power transition. The available source and kernel config do not demonstrate safe source retirement. **Deferred.** |
| **B. Write minimal HWC v1.x** | A framebuffer-target-only HWC 1.0 can still route GLES composition through one EGL swap and framebuffer post; it does not offload layer composition and has no evidenced frame-time benefit. Adding copybit/MDP would require solving the same buffer-retirement problem as A. A 1.1 implementation would additionally promise native-fence behavior the kernel does not provide. **Rejected for this revision.** |
| **C. Conclude HWC cannot help** | Not supported by the reviewed evidence. The presence of MDP3.03, an `MSMFB_BLIT` handler, and the CM11 HWC/copybit product selection leave a plausible offload path. This option cannot be selected without further evidence. |

## Benefit, risks, and confidence

- **Expected benefit (SOURCE-ONLY assessment):** framebuffer-only HWC: no expected composition speedup; it moves the swap/post call behind a HAL interface. A real MDP copybit/overlay may reduce Adreno/GLES work for some opaque or video layers, but the size of that benefit is unknown and it could add copies or waits. Do not infer the 60–85 ms median is caused by missing HWC.
- **Tearing and ownership:** an early layer release or ignored MDP completion can let GLES, camera, or video overwrite a buffer still read by DMA. Existing `fb_post()` does not establish retirement on every path. This is the primary blocker.
- **Fence deadlocks:** the device kernel has no Android sync core selected. Existing patches make unsupported legacy fence waits tolerate `ENOSYS`/`ENOTTY` and make `EGL_BAD_ALLOC` recoverable; neither patch turns an invalid fence into a completion signal. HWC must not fabricate signaled fences or return unsignaled fences that can strand SurfaceFlinger.
- **Memory and low-RAM:** the product uses `ro.config.low_ram=true` and the device has 512 MB RAM. A new intermediate full-screen buffer is 1,536,000 bytes at 480×800 RGBA8888 before stride/allocator overhead. Any additional queue or copy buffer consumes memory also needed by app layers and camera/video.
- **Power/blank:** software vsync must remain selected. Blank/unblank behavior must be serialized with pending panel transfers and verified across screen off/on; a successful callback return is not enough.
- **Camera/video:** overlays and copybit could alter a path used by camera preview, video playback, protected buffers, rotation, or YUV conversion. Those paths have not been qualified against a prospective HWC.
- **Confidence:** medium that this is the correct safe default given current evidence; low that it predicts the performance of a future correctly ported HWC.

## Revisit gate and measurement plan

No `debug.kyle.hwc` property is added while no HWC implementation has been selected or reviewed. The current source path remains GLES composition. A property cannot make an absent HAL appear or turn a no-op HAL into an accelerator.

If option A is proposed later, first add a HWC 1.0 implementation behind a default-off runtime switch, preserve `TARGET_NO_HW_VSYNC=true`, and prove `set()` performs exactly one swap/post. Only then run on the same installed build and same device state:

1. **A/off:** property off, cold launcher and Settings runs; 120 valid `dumpsys gfxinfo <package> framestats` frames each, same swipe script and idle/setup procedure as the existing records. Save median, p90, missed-frame count, CPU, `dumpsys meminfo`, `/proc/meminfo`, PMEM and LMK data.
2. **B/on:** set the switch on using the documented service restart/reboot requirement for that implementation; verify `dumpsys SurfaceFlinger` names the HWC module and reports the active version. Repeat the identical 120-frame runs and memory/CPU captures.
3. **A/off repeat:** return to off and repeat. Compare A/B/A distributions; reject a claimed gain if the two A runs drift materially or if memory, CPU, missed frames, or stability regress.
4. Check tearing, black/flickering layers, lockscreen and Quick Settings wallpaper, camera preview/capture, video playback, rotation, and repeated screen off/on. Capture logs for any first failure. Do not test encryption.

**NOT TESTED:** this is a future protocol, not a current HWC A/B test. No measurements can be taken with HWC on until an implementation passes source, compile, and buffer-retirement review. The protocol does not close the requested design decision.

## Source locations reviewed

- `device/samsung/kylessopen/BoardConfig.mk`, `device.mk`, `display-legacy/Android.mk`, `display-legacy/common.mk`, and `display-legacy/libgralloc/framebuffer.cpp`.
- CM13 `frameworks/native/services/surfaceflinger/DisplayHardware/HWComposer.cpp` and `hardware/libhardware/include/hardware/hwcomposer.h`.
- KarmaKernel `arch/arm/configs/karma_defconfig`, `include/linux/msm_mdp.h`, `drivers/video/msm/msm_fb.c`, `mdp_dma.c`, and `mdp.c`.
- Reference source: KylessPAC device tree commit `666fc991859d2e119d021d88fd8454b8f4e82fcd`; the corresponding display packages are requested by its `kylessopen.mk`. CM13-Y300 CAF display sources and I8552 legacy display sources are comparison material only, not proof of Kyle compatibility.
