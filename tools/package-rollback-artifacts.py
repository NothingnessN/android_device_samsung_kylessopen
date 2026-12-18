#!/usr/bin/env python3
"""Create and verify the four small TWRP rollback packages.

All inputs are hash checked before packaging. The output is kept under
~/kylessopen-artifacts and is never written to /tmp or to the Git tree.
"""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import zipfile

ROOT = Path(os.environ.get("KYLESSOPEN_ARTIFACTS", str(Path.home() / "kylessopen-artifacts")))
OUT = ROOT / "rollback-artifacts"
UPDATER = ROOT / "bt-fix/build/update-binary"
BT_ORIG = ROOT / "bt-fix/backup/libbt-vendor.so.orig"
GUI_ORIG = ROOT / "libgui/libgui.so.orig"
APN_ORIG = ROOT / "apn/apns-conf.xml.orig"
USB_SOURCE = Path(__file__).resolve().parent.parent / "device/samsung/kylessopen/configs/permissions/android.hardware.usb.accessory.xml"

EXPECTED = {
    BT_ORIG: "e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556",
    GUI_ORIG: "c58686ea532ac0ff682e6941f887db1f44270e023334bb2252144a3221be065d",
    APN_ORIG: "4f85c0f99b47dedb5637d60d658b2d79c290116b13c3f83d41ef21c2080e34a8",
    UPDATER: "da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640",
    USB_SOURCE: "2b7379daac8bbe8472d2db5c31ccd9824fe0c0571809fe51cd67c85e67e2a792",
}


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_checked(path: Path, expected: str) -> bytes:
    if not path.is_file():
        raise SystemExit(f"ERROR: missing required input: {path}")
    data = path.read_bytes()
    actual = digest(data)
    if actual != expected:
        raise SystemExit(f"ERROR: hash mismatch for {path}: expected {expected}, got {actual}")
    return data


def updater_script(lines: list[str]) -> bytes:
    return ("\n".join(["ui_print(\"NothingnessN\");", 'assert(getprop("ro.product.device") == "kylessopen");',
                         'assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));',
                         *lines, 'unmount("/system");', 'ui_print("Rollback complete. Reboot Android manually.");']) + "\n").encode()


def make_zip(name: str, payload: dict[str, bytes], script: bytes) -> Path:
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / name
    entries = {**payload, "META-INF/com/google/android/updater-script": script,
               "META-INF/com/google/android/update-binary": updater}
    with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for filename, data in entries.items():
            info = zipfile.ZipInfo(filename)
            info.create_system = 3
            mode = 0o755 if filename.endswith("update-binary") else 0o644
            info.external_attr = (0o100000 | mode) << 16
            archive.writestr(info, data)
    with zipfile.ZipFile(path) as archive:
        if archive.testzip() is not None or set(archive.namelist()) != set(entries):
            raise SystemExit(f"ERROR: ZIP integrity check failed: {path}")
        for filename, data in entries.items():
            if archive.read(filename) != data:
                raise SystemExit(f"ERROR: ZIP payload mismatch: {path}:{filename}")
    return path


updater = read_checked(UPDATER, EXPECTED[UPDATER])
bt = read_checked(BT_ORIG, EXPECTED[BT_ORIG])
gui = read_checked(GUI_ORIG, EXPECTED[GUI_ORIG])
apn = read_checked(APN_ORIG, EXPECTED[APN_ORIG])
read_checked(USB_SOURCE, EXPECTED[USB_SOURCE])

outputs = [
    make_zip("kylessopen-libbt-vendor-rollback.zip", {"libbt-vendor.so": bt}, updater_script([
        'assert(package_extract_file("libbt-vendor.so", "/system/lib/libbt-vendor.so"));',
        'set_metadata("/system/lib/libbt-vendor.so", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
        'delete("/system/etc/PSConfig_7820_rev26.psr");',
    ])),
    make_zip("kylessopen-apn-data-rollback.zip", {"apns-conf.xml": apn}, updater_script([
        'assert(package_extract_file("apns-conf.xml", "/system/etc/apns-conf.xml"));',
        'set_metadata("/system/etc/apns-conf.xml", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
    ])),
    make_zip("kylessopen-libgui-rollback.zip", {"libgui.so": gui}, updater_script([
        'assert(package_extract_file("libgui.so", "/system/lib/libgui.so"));',
        'set_metadata("/system/lib/libgui.so", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
    ])),
    make_zip("kylessopen-usb-accessory-rollback.zip", {}, updater_script([
        'delete("/system/etc/permissions/android.hardware.usb.accessory.xml");',
    ])),
]

manifest = OUT / "SHA256SUMS"
manifest.write_text("".join(f"{digest(path.read_bytes())}  {path.name}\n" for path in outputs))
print(manifest.read_text(), end="")
