# Legacy USB mode switching: prepared, not installed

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

This is a source proposal. Init's property acknowledgement does not prove
USB enumeration or a working MTP session. The four modes require device
validation after an approved boot-image build/install. No build, boot-image
repack, kernel change or flash was performed. A standalone system-file ZIP
does not replace the boot ramdisk actions; no init.d polling workaround was
prepared.

Mass storage is deliberately not added: the kernel supports the function,
but there are no mode triggers or validated LUN export/unmount flow in this
product. Internal storage is emulated, and the SD card is currently mounted
by vold. A gadget trigger alone is insufficient for a working storage export.

After the user approves a build and separately installs the resulting image:

1. Retain a known-good boot image for rollback and the existing accessory XML
   rollback ZIP. ADB/RSA tests require the user to be present.
2. Capture properties and gadget `functions`, `enable`, and `state` before,
   during and after selecting MTP/PTP with debugging enabled. Check init,
   UsbDeviceManager, MediaProvider and kernel logs.
3. Confirm the host enumerates MTP/PTP, the mode remains selected, and the
   expected storage is visible. Do not equate `sys.usb.state` with successful
   file transfer. Confirm adbd returns after reconfiguration.
4. Test variants without debugging and RSA authorization only after the
   explicit approval required by the user. Prepare host public-key recovery
   through TWRP first.
5. If boot or USB regresses, have the user restore the known-good boot image.
   The accessory rollback ZIP removes only the feature XML; it cannot undo a
   ramdisk change.

The intermittent Settings crash remains a separate investigation. The USB
selection capture shows EGL buffer/dequeue errors but no Java fatal exception
or native crash at the selection timestamp. Older Settings RenderThread
SIGSEGV records and the existing Surface dequeue error-guard patch are
documented in `VALIDATION_2026-12-17.md`; they do not identify the intermittent
USB chooser crash conclusively. This USB init proposal does not fix EGL.
