#!/usr/bin/env python3
"""Apply the two binary fixes required by the CM13 camera bring-up.

Run after extracting the Samsung ICS camera blobs into the generated
vendor/samsung/kylessopen proprietary set.

1. camera.msm7x27a.so
   - The blob's libexpat.so NEEDED entry is unused; the 12-byte dynstr slot
     is reused for libcamsh.so, the CM13 compatibility library.
   - The blob's exported HAL_MODULE_INFO_SYM ("HMI") is an all-zero
     hw_module_t in .data; rename it so libhardware's dlsym() falls through
     to the valid HMI provided by libcamsh.so.

2. liboemcamera.so
   - The generic picture-size table contains 2592x1944, which is larger than
     the S5K4ECGX 5 MP maximum (2560x1920). Filtering against the sensor
     maximum left 2048x1536 as the largest usable size (the "3.2 MP cap").
     Replace the entry with the sensor's real 5 MP size.
"""

import os
import struct
import sys

def vendor_system_root(vendor_dir):
    """Return the generated proprietary system tree selected by extraction."""
    if not os.path.isdir(vendor_dir):
        raise SystemExit("vendor tree does not exist: %s" % vendor_dir)
    makefile = os.path.join(vendor_dir, "kylessopen-vendor.mk")
    if os.path.islink(makefile):
        target = os.path.realpath(makefile)
        blob_set = os.path.dirname(target)
        system = os.path.join(blob_set, "system")
        if os.path.isdir(system):
            return system
    # Compatibility with the older hand-staged layout.
    legacy = os.path.join(vendor_dir, "proprietary", "legacy", "system")
    if os.path.isdir(legacy):
        return legacy
    raise SystemExit("run extract-files.sh before patching the camera blobs")


def patch_file(path, patches, check_only=False):
    with open(path, "rb") as f:
        data = bytearray(f.read())
    for offset, old, new, note in patches:
        if len(old) != len(new):
            raise SystemExit("%s: patch length mismatch (%s)" % (path, note))
        actual = bytes(data[offset:offset + len(old)])
        if actual == new:
            print("%s: already patched (%s)" % (path, note))
            continue
        if actual != old:
            raise SystemExit("%s: unexpected bytes at 0x%x for %s: %r" %
                             (path, offset, note, actual))
        data[offset:offset + len(old)] = new
        print("%s: patched 0x%x (%s)" % (path, offset, note))
    if not check_only:
        with open(path, "wb") as f:
            f.write(data)


def find(data, needle):
    i = data.find(needle)
    if i < 0:
        raise SystemExit("cannot find %r" % (needle,))
    return i


def main():
    check_only = False
    args = sys.argv[1:]
    if args and args[0] == "--check-only":
        check_only = True
        args = args[1:]
    if len(args) == 2 and args[0] == "--system-root":
        root = os.path.abspath(args[1])
    elif len(args) == 1:
        root = vendor_system_root(os.path.abspath(args[0]))
    elif len(args) == 0:
        device_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        android_root = os.path.abspath(os.path.join(device_dir, "../../.."))
        vendor_dir = os.path.join(android_root, "vendor/samsung/kylessopen")
        root = vendor_system_root(vendor_dir)
    else:
        raise SystemExit("usage: patch_camera_blobs.py [--check-only] [vendor-dir | --system-root system-dir]")
    lib = os.path.join(root, "lib")
    cam = os.path.join(lib, "hw/camera.msm7x27a.so")
    oem = os.path.join(lib, "liboemcamera.so")

    data = open(cam, "rb").read()
    expat = data.find(b"libexpat.so\x00")
    if expat < 0:
        # Already rewritten by a previous run.
        expat = find(data, b"libcamsh.so\x00")
    hmi = find(data, b"HMI\x00")
    # Refuse to patch if "HMI" is not the dynstr name of dynsym #9.
    dynstr_off = 0x3cb0
    if hmi != dynstr_off + 0xdc:
        raise SystemExit("HMI is not at the expected .dynstr offset: 0x%x" % hmi)

    patch_file(cam, [
        (expat, b"libexpat.so\x00", b"libcamsh.so\x00",
         "unused NEEDED slot -> CM13 camera shim"),
        (hmi, b"HMI\x00", b"ZMI\x00",
         "hide the empty HAL_MODULE_INFO_SYM"),
    ], check_only)

    data = open(oem, "rb").read()
    sizes = find(data, struct.pack("<II", 2592, 1944))
    if sizes != 0x845a8:
        raise SystemExit("picture-size entry not at expected offset: 0x%x" % sizes)
    patch_file(oem, [
        (sizes, struct.pack("<II", 2592, 1944),
         struct.pack("<II", 2560, 1920),
         "3.2 MP cap: 2592x1944 never fits the sensor"),
    ], check_only)


if __name__ == "__main__":
    sys.exit(main())
