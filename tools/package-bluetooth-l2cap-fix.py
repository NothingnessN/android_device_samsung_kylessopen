#!/usr/bin/env python3
"""Package the classic Bluetooth L2CAP BLE-guard library and exact rollback."""
from __future__ import annotations
import argparse
import hashlib
import os
from pathlib import Path
import zipfile

ROOT = Path(os.environ.get("KYLESSOPEN_ARTIFACTS", str(Path.home() / "kylessopen-artifacts"))) / "bt-stack-fix"
OUT = ROOT / "artifacts"
UPDATER = ROOT.parent / "bt-fix/build/update-binary"
ORIGINAL = ROOT / "backup/bluetooth.default.so.orig"
ORIGINAL_SHA = "0b1a5de70a10c5c1f3f554e5cf06413c602663ede5b4bf544e6345eea3cb4dea"
UPDATER_SHA = "da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640"
LIB = "bluetooth.default.so"
PATH = "/system/lib/hw/bluetooth.default.so"


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def checked(path: Path, expected: str) -> bytes:
    if not path.is_file():
        raise SystemExit(f"ERROR: missing input: {path}")
    data = path.read_bytes()
    if digest(data) != expected:
        raise SystemExit(f"ERROR: hash mismatch: {path}")
    return data


def script(install: bool) -> bytes:
    lines = [
        'ui_print("NothingnessN");',
        'assert(getprop("ro.product.device") == "kylessopen");',
        'assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));',
    ]
    if install:
        lines += [
            f'assert(package_extract_file("{LIB}", "{PATH}"));',
            f'set_metadata("{PATH}", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
            'ui_print("Classic Bluetooth L2CAP guard installed. Reboot Android manually.");',
        ]
    else:
        lines += [
            f'assert(package_extract_file("{LIB}", "{PATH}"));',
            f'set_metadata("{PATH}", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
            'ui_print("Original Bluetooth library restored. Reboot Android manually.");',
        ]
    lines.append('unmount("/system");')
    return ("\n".join(lines) + "\n").encode()


def package(name: str, library: bytes, updater: bytes, install: bool) -> Path:
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / name
    entries = {LIB: library, "META-INF/com/google/android/updater-script": script(install),
               "META-INF/com/google/android/update-binary": updater}
    with zipfile.ZipFile(path, "w") as z:
        for key, data in entries.items():
            info = zipfile.ZipInfo(key)
            info.create_system = 3
            info.external_attr = (0o100000 | (0o755 if key.endswith("update-binary") else 0o644)) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    with zipfile.ZipFile(path) as z:
        if z.testzip() is not None or set(z.namelist()) != set(entries):
            raise SystemExit(f"ERROR: invalid ZIP: {path}")
        for key, data in entries.items():
            if z.read(key) != data:
                raise SystemExit(f"ERROR: payload mismatch: {path}:{key}")
    return path


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--library", type=Path)
    ap.add_argument("--sha256")
    args = ap.parse_args()
    if (args.library is None) != (args.sha256 is None):
        ap.error("--library and --sha256 must be supplied together")
    original = checked(ORIGINAL, ORIGINAL_SHA)
    updater = checked(UPDATER, UPDATER_SHA)
    outputs = []
    if args.library:
        built = checked(args.library, args.sha256)
        if built[:4] != b"\x7fELF" or digest(built) == ORIGINAL_SHA:
            raise SystemExit("ERROR: expected a changed ELF bluetooth.default.so")
        outputs.append(package("kylessopen-bluetooth-l2cap-fix-install.zip", built, updater, True))
    outputs.append(package("kylessopen-bluetooth-l2cap-fix-rollback.zip", original, updater, False))
    manifest = OUT / "SHA256SUMS-bluetooth-l2cap-fix"
    manifest.write_text("".join(f"{digest(p.read_bytes())}  {p.name}\n" for p in outputs))
    print(manifest.read_text(), end="")


if __name__ == "__main__":
    main()
