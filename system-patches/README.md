# System patches (vold and other system/ components)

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
