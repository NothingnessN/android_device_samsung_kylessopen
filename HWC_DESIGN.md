# GT-S7560 Hardware Composer experiment

**Decision: option A was investigated; this source revision uses a narrowly scoped CPU-copy HWC 1.0.** MDP3.03 PPP copybit is disabled because a userspace drain blit cannot report all interrupted-wait and failed-drain cases safely. The CPU implementation copies only one full-screen opaque primary-display RGB layer with an exact source/framebuffer size, format, stride, crop and transform match. All other layers stay GLES-composed. The runtime property is `debug.kyle.hwc`, default off. Confidence in correctness of the CPU buffer handoff is **medium** pending target-device testing; confidence in a performance gain is **low** until measured.

This is **SOURCE-ONLY**. No HWC module build, device install, A/B/A run, flash or reboot was performed. The current code does not use CAF copybit or `MSMFB_BLIT`; no performance benefit is claimed.

## Why the MDP path is disabled

### Kernel source evidence for a drain blit

The reviewed tree is `/srv/android/cm13/kernel/samsung/kylessopen`.

- **VERIFIED (source):** `drivers/video/msm/mdp_ppp.c:621-622` calls `mdp_ppp_pipe_wait()` before programming a new PPP operation. `drivers/video/msm/mdp.c:1211-1227` waits on `mdp_ppp_comp` when `mdp_ppp_waiting` is true. The PPP interrupt handler at `mdp.c:1707-1716` handles `MDP_PPP_DONE`, clears `mdp_ppp_waiting`, and completes `mdp_ppp_comp`. With the interrupt delivered and a valid drain request reaching `mdp_start_ppp()`, the second request cannot start until the previous PPP completion is reported.
- **VERIFIED (source):** `mdp.c:1215-1225` uses `wait_for_completion_interruptible_timeout(..., 5 * HZ)`. It returns negative for an interrupt, zero for timeout, and positive for completion. `mdp_ppp.c:621-622` loops while the result is `<= 0`; timeout and interruption are retried indefinitely rather than returned to the ioctl caller.
- **VERIFIED (source):** the new PPP operation's own wait at `mdp.c:1303-1310` uses `wait_for_completion_killable()` but discards its return value, then disables the PPP IRQ. If that wait is interrupted before PPP_DONE, `mdp_ppp_waiting` may remain true while the IRQ is disabled. A later drain can then spin in the preceding interruptible wait without a way for this HWC to detect the failure or return a lost-frame result.
- **VERIFIED (source):** `msm_fb.c:2719-2740` can reject a request before `mdp_blit()` due to `copy_from_user()` or invalid request count. `mdp_ppp.c:1317-1355` can reject image lookup or format/request validation before it reaches `mdp_start_ppp()`. These failures do not establish that a preceding PPP operation completed. A successful ioctl for a valid request proves the drain crossed the previous-operation wait, but a failed drain does not.
- **VERIFIED (source):** after reaching `mdp_start_ppp()`, `mdp_ppp_blit()` returns success at `mdp_ppp.c:1488-1590`; the newly submitted request's own completion wait is not propagated. Thus the ioctl return can act as a barrier for the *previous* PPP operation only if the drain itself reached and passed the prior-operation wait. It is not a general completion fence for its own operation.

**Ownership proof verdict: INSUFFICIENT for the requested failure contract.** A successful, validated drain could retire the preceding PPP copy, but userspace cannot distinguish a drain rejected before the wait from a wait that is retrying indefinitely. In the interrupted kickoff case, the ignored wait result and disabled IRQ can strand the drain. The design requires failed or interrupted drain handling to return to HWC, retain locks, count a lost frame, and trip the breaker; this kernel path cannot provide that result. Therefore MDP copybit is disabled in the HWC and no drain blit is issued. No kernel source was changed.

## CPU-only composition rules

`prepare()` reads `debug.kyle.hwc` every frame. The property defaults to `0`; setting it to `1` enables this HWC without restarting SurfaceFlinger. The first candidate must be the topmost layer and must be opaque (`HWC_BLENDING_NONE`), primary display, supported RGB format, full-screen, no crop, no transform, and match framebuffer width, height and format. `set()` also requires the EGL render target stride to equal the source width.

For a candidate, `set()` calls `glFinish()`, acquires a genlock read lock on the source and a write lock on the EGL framebuffer target, copies visible rows with `memcpy`, checks both unlock results, then calls `eglSwapBuffers()` exactly once. If validation or a lock/copy/unlock fails, it counts and logs a lost frame and does not swap that incomplete target. Three consecutive CPU composition failures open the circuit breaker; later `prepare()` calls mark every layer `HWC_FRAMEBUFFER`. When disabled, blanked, or breaker-open, `set()` only performs the normal EGL swap.

This CPU path can be slower than GLES and may hold a genlock lock while copying 480×800 pixels. It is an experiment and may be removed if measurements show no repeatable benefit or any CPU, memory, stability, or visual regression.

## Counters and inspection

`dumpsys SurfaceFlinger` should show `GT-S7560 CPU HWC 1.0 (MDP disabled)` with requested/active state, eligible layer count, CPU copy count and accumulated copy time, lost frames, and breaker trips. The module logs initialization, dropped frames, and circuit-breaker activation. These counters are source-defined and **NOT TESTED** until the module is built and run.

## Known risks

- The kernel has no Android native sync/release/retire fences selected. CPU copy relies on successful genlock acquisition and the SurfaceFlinger/EGL buffer handoff.
- `MDP_DMA_P_DONE` remains the panel-read completion indication, but the MDP DMA2 wait return is ignored in the kernel. The framebuffer page may still be read by the panel after `eglSwapBuffers()` or framebuffer post. This HWC does not fix or claim to prove panel retirement.
- Screen blank is tracked through HWC 1.0 `blank()` and `FBIOBLANK`; reset/error recovery beyond that callback has not been tested.
- The current permissive build already assigns `/dev/genlock` mode `0666` in `ueventd.kylessopen.rc`; CM13 supplies the framebuffer node rule. No extra ueventd rule is needed for this CPU HWC. For a future enforcing build, allow only the SurfaceFlinger display domain to read/write the genlock device and framebuffer node, and allow read access to the `debug.kyle.hwc` property. Those policy rules are not added because this source set runs permissive.
- CPU copy may race if any producer/consumer does not honor this legacy genlock contract. Failed unlock is counted as a lost frame, but the underlying ownership state may be uncertain.
- Full-screen exact-match qualification is intentionally restrictive. Camera, video, rotation, translucent layers, alternate stride, and non-primary displays stay on GLES and are not accelerated.
- Three framebuffers and `TARGET_NO_HW_VSYNC := true` remain required. The module emits software 60 Hz vsync; timing accuracy on the panel is unverified.
- Preserve the protected kernel files `melfas_ts.c`, `acpuclock-7201.c`, and `Kconfig`; this work makes no kernel commit.

## Install and runtime switch

The install/rollback package builder is `device/samsung/kylessopen/tools/build-hwc-zips.sh`. Both updater scripts start with `ui_print("NothingnessN");`. The install script uses this recovery's registered `set_metadata` function for ownership, mode, and SELinux label. Keep the ARM module and generated ZIPs in scratch storage; do not add binaries to Git.

```sh
adb shell setprop debug.kyle.hwc 0   # GLES passthrough
adb shell setprop debug.kyle.hwc 1   # CPU-copy HWC where eligible
adb shell dumpsys SurfaceFlinger
```

The property is sampled in `prepare()`; make the change while continuously rendering and verify the dump's requested/active state.

## Measurement plan

Use the same phone, build, display state, idle procedure and scripted swipe for all runs. Collect 120 valid frames for Trebuchet and Settings in **A/B/A** order: property off, on, off. Record median and p90 frame time, missed frames, CPU, `dumpsys meminfo`, `/proc/meminfo`, and HWC counters. `tools/hwc-ab.sh` requires Bluetooth off and fixed manual brightness, restores the property to off on exit, aborts if HWC lost-frame counters increase, and marks the comparison invalid unless all six runs contain at least 120 valid frames. The HWC dump's accumulated CPU-copy nanoseconds divided by copy count gives the in-path mean, including both genlock operations. Require at least 120 eligible CPU copies for a stable 480×800 estimate. If the normal workload does not produce an eligible full-screen opaque layer, the microbenchmark is **NOT MEASURED** and needs a test app that creates that exact layer shape. Keep raw logs outside Git.

Accept a gain only if the two off runs are close, the on run improves frame-time distributions repeatably, and CPU, memory, stability, and missed frames do not regress. If one-frame 480×800 CPU copy including genlock is not clearly below the median GLES composition time, conclude **“CPU-only HWC did not demonstrate a useful gain.”**

Visual checks: tearing; black/flickering layers; lockscreen and Quick Settings backgrounds; camera preview and capture; video playback; rotation; repeated screen off/on. Do not test encryption.

## Status

| Item | Status | Evidence |
| --- | --- | --- |
| HWC 1.0 source and CPU-only wiring | **VERIFIED (RUNTIME)** | Module installed from the standalone ZIP and loaded by SurfaceFlinger; it is not in the ROM product package list |
| MDP drain ownership | **VERIFIED: insufficient under interruption/failure** | Kernel references listed above |
| ARM syntax check | **VERIFIED** | ARM GCC 4.9 `-fsyntax-only -Wall -Wextra -Werror -std=gnu++11` against CM13 `system/core`/`libhardware`/EGL and device/kernel headers |
| HWC `mmm` build | **VERIFIED** | Ubuntu 14.04 `cm13build:14.04`; HWC-only `mmm`, `-j2` |
| Install and rollback ZIPs | **VERIFIED (BUILT)** | Generated in scratch storage; handset installation remains untested |
| HWC CPU-copy path | **FAILED (RUNTIME)** | 45 eligible attempts, 0 copies, 45 render-target validation losses; property restored to `0` |
| CPU microbenchmark and A/B/A | **NOT TESTED** | Stopped after repeated frame-loss errors; diagnose render-target mismatch and rebuild before retrying |
