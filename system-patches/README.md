# System patches (vold and other system/ components)

For a clean, reproducible source replay, use [`replay/README.md`](replay/README.md)
and `tools/replay-source-snapshots.sh`. The snapshots preserve the complete
currently modified source files, including the fixes below plus additional
project deltas. Do not apply the focused patches below on top of those
snapshots.

The handoff's `device/samsung/kylessopen/proprietary-files.txt` is the
authoritative source/destination list for the legacy RIL/QMI and camera files.
After extraction, run `device/samsung/kylessopen/tools/patch_camera_blobs.py`
to patch the two camera binaries in the local vendor tree. The generated
`kylessopen-vendor.mk` then installs them from `/system` paths listed in that
file; proprietary payloads are not committed.

The handoff tree contains only device, kernel and vendor sources.  Changes to
`system/vold` are kept here as patches and applied to the full build tree at
`/srv/android/cm13`.

## 0001-vold-Use-five-field-dm-crypt-table-for-software-FDE.patch

Qualcomm's HW-FDE commit `a7219c6` changed the dm-crypt table string to append
an unconditional sixth field.  The 3.0 kernel's dm-crypt target reports
version 1.10 and `crypt_ctr()` requires exactly five fields, so every
software encryption or decryption table load failed with
`device-mapper: ... crypt: Not enough arguments`.  This is the root cause of
the 2026-12-13 partially-encrypted `/data`.

The patch keeps the sixth field only for Qualcomm's `req-crypt` target and
restores the upstream five-field table for software `crypt`.  `allow_discards`
is still appended only on kernels that advertise dm-crypt >= 1.11.

Apply from `system/vold`:

    git apply /path/to/0001-vold-Use-five-field-dm-crypt-table-for-software-FDE.patch

Then rebuild `vold` or the system image.

## 0002-netd-Tolerate-missing-fib-rule-UID-ranges.patch

CM13's `netd` builds every policy rule with `FRA_UID_START`/`FRA_UID_END`
(and `RTM_NEWRULE` rejects the whole message with `EINVAL` on a kernel that
does not implement those attributes).  The 3.0.101 KarmaKernel stops at
`FRA_OIFNAME`, so `ip rule add uidrange ...` fails and, more importantly,
`RouteController::addInterfaceToPhysicalNetwork()` failed in its first
UID-root rule.  `addInterfaceToNetwork()` therefore returned `EINVAL`, `wlan0`
was never placed in a netId, and the framework got no default route or DNS;
`IpReachabilityMonitor` then declared `LOST_PROVISIONING` and the link was
torn down a few seconds after DHCP.

The patch remembers the first `EINVAL` while adding a UID rule and retries the
same message with the UID attributes omitted.  Plain netId/fwmark rules then
succeed, giving the interface its routes and DNS.  Per-UID policy routing is
not available on this kernel; that is inherent to the old fib-rules ABI, not a
regression.  Both the rule and route senders also log the failing attributes
to make future netlink errors diagnosable.

Apply from the root of the full CM13 tree:

    git apply /path/to/0002-netd-Tolerate-missing-fib-rule-UID-ranges.patch

Then rebuild `netd` or the system image.

## GT-S7560 platform changes

Apply each remaining patch with `git apply` in the indicated CM13 project.

| Patch | Project | Purpose |
| --- | --- | --- |
| 0003 | `hardware/ril` | Handle Samsung QCRIL v6 card status and unsolicited events |
| 0004 | `packages/apps/Browser` | Use software rendering for Browser |
| 0005 | `frameworks/base` | Complete classic Bluetooth startup without the LE feature |
| 0006 | `hardware/libhardware_legacy` | Keep the same AR6003 firmware across modes |
| 0007 | `packages/apps/Camera2` | Select PhotoModule and API1 for JPEG capture |

The Bluetooth bridge uses the CSR7820 boot UART at 115200 baud with odd
parity. It does not load Qualcomm firmware. Discovery was tested after
manually advancing BLE_ON to ON. Verify automatic startup and pairing on
the rebuilt system. Audio streaming at this UART speed remains untested.

Both cameras use the QVGA profile. The HAL shim copies one 320x240 YUV420
frame before returning the PMEM buffer. Update the frame size handling
before enabling higher resolutions. Check audio sync on longer clips and
repeat photo capture in the rebuilt Camera2 app.

## 0008-logd-bound-kernel-tag-parser.patch

Apply in `system/core`. **SADECE KAYNAKTA**: the installed `logd.klogd`
crashed in kernel message parsing. Truncated bracketed tags can exhaust
`taglen` inside the loop and decrement it again, and short tags can cause
out-of-range comparisons. Bound those accesses and check the message
pointer before subtracting it from the end of the input.

Host validation extracts the actual parser block and places non-NUL-terminated
inputs immediately before a protected page:

    python3 system-patches/tests/check_logklog_bounds.py /srv/android/cm13/system/core/logd/LogKlog.cpp

The unpatched code crashes; the patched code passes boundary cases and
200,000 generated lines with AddressSanitizer/UndefinedBehaviorSanitizer.
This does not replace a built `logd` test. The runtime workaround currently
sets `logd.klogd=false`; kernel evidence is collected through `dmesg`.

## 0009-kylessopen-mpeg4-decoding-timestamps.patch

Apply in `frameworks/av`. **SADECE KAYNAKTA**: only `TARGET_DEVICE=kylessopen`
enables the change and only `OMX.google.mpeg4.encoder` uses it. This encoder
advertises I/P pictures and zero B frames. Rate control can emit empty output;
ACodec recycles that output without notifying MediaCodecSource. Its input DTS
queue otherwise retains skipped frame times. Retire inputs through the current
output timestamp and use DTS=PTS for this encoder.

In private sample analysis the maximum PTS-DTS gap was 0.528400 s (58 s clip)
and 1.486022 s (longer clip). There is also an independent long-clip audio/video
end-time gap. Rebuild validation must check both packet timing and a visible,
audible event; no handset sync fix is claimed. No additional file is installed
under `/system`; the changed library size must be measured after the owner builds.
