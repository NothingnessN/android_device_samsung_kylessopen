# Legacy USB mode switching: post-install validation

The accessory-feature XML starts UsbService but does not implement MTP/PTP
gadget configuration. On this device `sys.usb.configfs=0`. The installed
`/init.usb.rc` supplies `none`, `adb` and accessory actions, but no `mtp`,
`mtp,adb`, `ptp`, or `ptp,adb` actions. The configfs actions require
`sys.usb.configfs=1` and do not apply to this legacy kernel.

The device `ramdisk/init.kylessopen.rc` now supplies those four actions. It is
copied to `/init.qcom.rc` by the existing `device.mk` rule and imported by
`/init.rc` when `ro.hardware=qcom`. Existing ADB fallback and boot default
remain unchanged. The new actions use Google vendor ID `18d1`, product IDs
`4EE1`/`4EE2` for MTP without/with ADB, and `4EE5`/`4EE6` for PTP. They select
the legacy gadget function, enable the gadget, start adbd for ADB variants,
and acknowledge `sys.usb.state` as the existing platform actions do.

The ramdisk change is committed as `f38a8ba`. A boot image was repacked from the
captured 12 MiB boot partition without changing the kernel. The owner reports
installing the corrected boot ZIP and widget ZIP in TWRP, booting Android, then
selecting **File transfer (MTP)** from the USB notification and observing a
real mode change. This is **DOĞRULANDI (owner-reported device test)** for the
legacy init-trigger path; the report does not by itself prove host-side file
enumeration or copying. The corrected boot ZIP hash is recorded below. No
init.d polling workaround was prepared.

The separate widget package supplies
`android.software.app_widgets.xml`, which is copied by `device.mk`. Live
read-only ADB confirms the file matches the source, PackageManager reports
`android.software.app_widgets`, and Binder `service list` contains
`appwidget: IAppWidgetService`: **DOĞRULANDI**. A physical home-screen widget
addition has not been reported and remains **TEST EDİLMEDİ**.

Mass storage is deliberately not added: the kernel supports the function,
but there are no mode triggers or validated LUN export/unmount flow in this
product. Internal storage is emulated, and the SD card is currently mounted
by vold. A gadget trigger alone is insufficient for a working storage export.

The owner took a TWRP **Backup → Boot** backup before installation; this is
confirmed by the recovery log. The corrected installer checks product name,
recovery fstab, block device `179:8`, 24,576 sectors and expected current
SHA-256, and verifies its hash-named backup under
`/sdcard/kylessopen-boot-backups/` before writing. The rollback ZIP expects the
patched boot hash. If a future write is interrupted and the current hash is
neither known image, restore the TWRP Boot backup rather than forcing a guarded
ZIP.

The remaining owner-side checks are to leave MTP selected long enough for a
live property capture, confirm the computer enumerates the phone as MTP and can
copy a small file, and physically add a launcher widget. RSA authorization,
revoke-authorizations and deliberate cable-replug testing remain separate
follow-ups; do not run them until MTP works and the owner approves. For a normal
boot regression, the owner can install the boot rollback ZIP while the current
image matches its patched-hash guard, remove the widget feature with its
rollback ZIP, and reboot once. Restore the TWRP Boot backup if the boot hash is
unexpected or recovery cannot boot.

The intermittent Settings crash remains a separate investigation. The USB
selection capture shows EGL buffer/dequeue errors but no Java fatal exception
or native crash at the selection timestamp. Older Settings RenderThread
SIGSEGV records and the existing Surface dequeue error-guard patch are
documented in `VALIDATION_2026-12-17.md`; they do not identify the intermittent
USB chooser crash conclusively. This USB init proposal does not fix EGL.

## Independent artifact audit, 2026-12-18

All four ZIPs pass `unzip -t`; updater scripts begin with
`ui_print("NothingnessN");`. SHA-256 values are recorded in each artifact
directory's `SHA256SUMS`:

| Package | SHA-256 | Expected current boot hash | Rollback target |
| --- | --- | --- | --- |
| USB boot install (corrected) | `3b5c531906e41a6f490f6af32125fd1cf4affc678427df77d2d8cf4765fa1e10` | Original partition `9a052e64…` | Patched ramdisk image |
| USB boot rollback (corrected) | `1694424b3f6169ef5cb623762ea0288470b909421666523e3db765a9af827796` | Patched image `07cb3689…` | Original partition |
| App widgets install | `5fb9ce61a58fa78125228062da7d5d2e4925adfa8364c19208098592fe053548` | kylessopen product | Adds feature XML |
| App widgets rollback | `41aa92fc5d37d0e5227bd5337670926b1ac499912477d5ddc5aa879194486d9a` | kylessopen product | Deletes feature XML |

The boot payload is exactly 12 MiB, starts with `ANDROID!`, retains the original
5,190,672-byte kernel (`c061ac8f…`), and has a valid gzip-compressed newc
ramdisk. The source comparison found 40 ramdisk entries and exactly one changed
entry, `init.qcom.rc`; its original contents are followed by only the four
MTP/PTP property actions. The repacked image hash is `07cb36890b29d48573a2352556dd58f9882d81b2a014bec965941da17c62b32a`.
The captured `boot-out-original.img` is the exact prefix of the original device
partition and all remaining partition bytes are zero.

The recovery BusyBox applet table contains `awk`, `sha256sum`, `dd`, `mkdir`,
`date`, `sync`, and `cat`. The ARM recovery binary could not be executed on the
host, so applet presence was checked from its embedded applet-name table.
Host-side sandbox runs exercised install and rollback with regular files under
`~/kylessopen-artifacts/usb-boot-20261218/audit-sandbox/`: both wrote the
expected payload; a wrong current hash and a simulated failed backup write
aborted without changing the target. No real block device was opened or
modified. **DOĞRULANDI (static/package/sandbox); device installation TEST EDİLMEDİ.**

### Recovery error and corrected BusyBox invocation

The first boot ZIP attempt stopped before any boot-partition write. TWRP logged
`kylessopen-usb-boot-busybox: applet not found` on the first `awk` invocation;
the packaged multi-call binary was executed under a non-`busybox` basename, so
its applet dispatcher did not recognize the command. The widget ZIP had already
reported success. Read-only checks after the failure show boot partition hash
still `9a052e6406b1ef2f707e56159e99c3975dc5f430b51fefab439501b4d03c6e05` and no
`/sdcard/kylessopen-boot-backups/` directory; there was no boot write.

The packager now extracts and invokes the same recovery BusyBox as
`/tmp/busybox`, preserving the dispatcher basename. TWRP's `/sbin/busybox`
successfully ran both `awk` and `sha256sum`; `dd` reports support for
`conv=fsync`. The corrected install and rollback ZIPs pass `unzip -t`, payload
and updater checks, and basename-aware sandbox cases for install, rollback,
wrong-hash abort, and failed-backup abort. Corrected hashes are in the table
above and `SHA256SUMS`; the earlier boot ZIP hashes are superseded. The corrected
ZIPs were subsequently installed by the owner; see the post-install validation
below. The original BusyBox-basename diagnosis and corrected hashes remain as
package history.

## Post-install device validation, 2026-12-18

The owner reports installing the corrected USB boot ZIP and widget ZIP in TWRP,
booting Android, then selecting **File transfer (MTP)** from the USB
notification. The owner observed that USB mode now really changes. This is
**DOĞRULANDI (owner-reported device test)** for the MTP init-trigger path and
the first successful functional test of the ramdisk fix. Computer-side MTP
enumeration and a completed file copy are not yet confirmed.

Read-only ADB snapshots later in this session consistently observed the phone
in its ADB-only mode, not MTP: `persist.sys.usb.config=adb`,
`sys.usb.config=adb`, `sys.usb.state=adb`, legacy `functions=adb`,
`enable=1`, gadget `state=CONFIGURED`, and `sys.usb.configfs=0`. The values
were stable across four samples. This is a valid ADB-mode snapshot, but does
not establish how long the owner's MTP selection persisted; no live capture was
taken while MTP was selected. Persistence across idle time, cable replug, or
reboot remains **TEST EDİLMEDİ**. The ADB host did not time out during this
bounded read.

The widget XML exists on `/system` and its bytes match the packaged source.
PackageManager reports `android.software.app_widgets`, and Binder lists
`appwidget: IAppWidgetService`: **DOĞRULANDI**. Physically adding a widget to
the home screen remains **TEST EDİLMEDİ**.

Crash check: the current `logcat -b crash` buffer is empty; a bounded recent
events-buffer scan has no non-Bluetooth `am_crash`, `am_anr`, Java fatal, or
native fatal entries. Current Dropbox crash-entry timestamp lists exactly
match the 10-minute pre-install watch; no new Settings, Trebuchet, Browser, or
system-server Dropbox record was added. The Android shell cannot enumerate
`/data/tombstones` (`Permission denied`), so a direct post-install tombstone
inventory is unavailable. Accessible crash evidence is **GEÇİCİ DOĞRULANDI**
as clean; Bluetooth SIGABRT entries remain outside this investigation.
Summary-only evidence is retained outside Git under
`~/kylessopen-artifacts/usb-mtp-postinstall-20261218/`.

### Separate intermittent ADB stall

The owner reports that after the phone remains connected to the PC for a while,
ADB commands stop responding; unplugging and reconnecting the cable restores
ADB. Track this as a separate USB transport/gadget-resume issue, not as an MTP
init-trigger failure. It is **GEÇİCİ DOĞRULANDI (owner report)**; the root cause
has not been reproduced or established. The current read-only session responded
normally, and no kernel, property, service, or cable state was changed by the
agent.

Source review supports several hypotheses but selects none: framework
`UsbDeviceManager.setUsbConfig()` deliberately switches through `none` and
waits up to one second for `sys.usb.state`; legacy `android_usb` function
switches disconnect/reconfigure/reconnect the gadget; `msm72k_udc.c` marks the
link `USB_STATE_SUSPENDED` on `STS_SLI`, then on `STS_PCI` marks it configured,
acquires the USB wake lock and calls the gadget resume callback. A stale adbd
USB transport, UDC/PHY suspend-resume handling, or a function-transition race
are plausible. No failure-time host trace or correlated kernel/adbd log exists,
so all are **TEST EDİLMEDİ** as root causes. The next useful capture must pair
host-side `adb devices`/transport state with device USB state and kernel/adbd
logs immediately before and after the stall; do not infer a code fix from a
post-replug snapshot. No kernel change is proposed or made.

## Display pipeline follow-up, 2026-12-18

The installed UI has a 60 Hz SurfaceFlinger configuration and nominal 16.67 ms
refresh period, while the 120-frame Trebuchet sample remains slow (p50 84.21 ms,
p90 95.04 ms, approximately 96–99% janky in the recorded runs). Sampled app and
SurfaceFlinger threads were not CPU-saturated. This rules against a simple
single-thread CPU ceiling, but does not separate GPU composition from waiting
for MDP/DMA completion.

The live framebuffer reports `480x800`, 32 bpp, three virtual pages, and
`mipi dsi cmd panel`; SurfaceFlinger reports 60.000002 fps. A static-screen
`--latency` capture returned mostly zero/invalid present timestamps. The
framebuffer debugfs reports `vsync_enable=1`, `hw_vsync_mode=1`, and notifier
period 0; SurfaceFlinger reports `VSYNC state: disabled` and `soft-vsync:
disabled`. These are different kernel-panel and framework controls. After the
owner reconnected the cable, eight synthetic Settings swipes completed. The
SurfaceFlinger latency ring then contained 29 valid timestamps and 27 positive
intervals; 23 intervals at or below 250 ms had a 33.33 ms median. Four longer
gaps (up to 35.27 s) make this unsuitable as a clean continuous-draw benchmark.
Thread `wchan` samples showed SurfaceFlinger and RenderThread in `ep_poll` or
`futex_wait`, not blocked in a named framebuffer wait. These snapshots do not
exclude short kernel waits between samples.

Interrupt sampling is variable: one five-second interval around the initial
screen interaction counted 39 MDP and 38 framebuffer updates; a later quiet
five-second interval counted zero for MDP, MIPI_DSI, and framebuffer
`frame_count`. During eight subsequent synthetic swipes, seven MDP/MIPI_DSI/frame
count events were counted over 13.50 seconds (the host-side ADB command sequence
itself took most of that interval). This is too sparse and command-limited to
estimate a steady panel refresh rate. Captures are retained privately under
`~/ky-evidence/display-followup-20261218/`.

Source review confirms the NT35510 Hydis WVGA panel is configured for DSI video
mode and `frame_rate = 60 /* FIXME */`. The video update path waits on the
MDP-DMA completion and ignores the killable-wait result. `mipi_dsi.c` uses
`mipi.frame_rate` to estimate the DSI clock only when the panel `clk_rate` is
zero; this panel supplies `clk_rate = 499000000`, so that fallback is bypassed.
`msm_fb.c` also exports the 60 value in `var->reserved[4]`. Therefore the FIXME
does not establish a 60-fps software cap or prove that changing the value would
improve composition. It marks the panel rate as unqualified; physical refresh
and DSI timing still need measurement. Changing the legacy display build flag
to request hardware vsync is feasible to compile, but this target has no HWC
and the kernel's MDP vsync callback itself comments that GPIO interrupt timing
was inaccurate. Treat enabling framework hardware vsync as a risky experiment
requiring a build, boot and matched frame-latency test.

| Before → after | Label | Evidence | Rollback |
| --- | --- | --- | --- |
| HWC absent / `TARGET_NO_HW_VSYNC=true` → unchanged; framework HW vsync remains disabled | **DOĞRULANDI** | `BoardConfig.mk`, SurfaceFlinger capture | No change |
| Launcher p50 ~84 ms → 8 Settings swipes yielded 29 valid SurfaceFlinger timestamps, noisy 33.33 ms median for 23 bounded intervals; MDP/DMA wait remains a source candidate | **GEÇİCİ DOĞRULANDI** | `qs-black-launcher-gfxinfo-1380.txt`, private `display-followup-20261218/`, kernel `mdp_dma_dsi_video.c` | No runtime change |
| NT35510 `frame_rate=60 /* FIXME */` → source unchanged, refresh qualification incomplete | **SADECE KAYNAKTA** | `mipi_NT35510_video_hydis_wvga_pt.c:357` | No change |

Current evidence favors expensive GLES composition and a possible
display-pipeline wait, rather than sustained application CPU saturation. The
exact split between Adreno rendering and MDP/DMA/panel completion remains
**TEST EDİLMEDİ**. A flat continuous-drawing workload was not available in the
installed app set; the Settings swipe sequence is an interaction sample, not a
replacement for that test.
Best next steps by risk/reward:

1. **Low risk / high information:** repeat SurfaceFlinger latency and
   `/proc/interrupts` sampling during a controlled scroll and a known continuous
   drawing workload; capture per-thread `wchan` at the same time. This requires
   a responsive ADB shell and a repeatable drawing producer.
2. **Medium risk / moderate information:** qualify the existing 60 Hz panel
   timing against a working-vsync trace and the NT35510 timing table. Do not
   change `frame_rate` based only on the FIXME comment.
3. **High risk / uncertain gain:** build a separate `TARGET_NO_HW_VSYNC=false`
   trial and compare matched frame pacing, teardown, suspend/resume, and panel
   stability. No display-specific kernel or boot-image change is approved or
   prepared.
