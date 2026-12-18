#!/usr/bin/env python3
"""Package the v3 diagnostic BT build with the 115200/no-flow PS profile.

Run on the host; reads /srv and writes only ~/kylessopen-artifacts/bt-fix/artifacts.
The original PSR is retained unchanged. Neither PSR nor binaries belong in git.
"""
import argparse
import hashlib
import os
from pathlib import Path
import re
import zipfile

BASE = Path(os.environ.get('KYLESSOPEN_ARTIFACTS', str(Path.home() / 'kylessopen-artifacts'))) / 'bt-fix'
OUT = BASE / 'artifacts'
SCRIPT = 'META-INF/com/google/android/updater-script'
UPDATER = 'META-INF/com/google/android/update-binary'
LIB = 'libbt-vendor.so'
PSR = 'PSConfig_7820_rev26.psr'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def checked(path, expected):
    if not path.is_file():
        raise ValueError(f'Missing required input: {path}')
    data = path.read_bytes()
    if digest(data) != expected:
        raise ValueError(f'Unexpected input hash: {path}')
    return data


def script(rollback=False):
    lines = [
        'ui_print("NothingnessN");',
        'assert(getprop("ro.product.device") == "kylessopen");',
        'assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));',
        f'assert(package_extract_file("{LIB}", "/system/lib/{LIB}"));',
        f'set_metadata("/system/lib/{LIB}", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
    ]
    if rollback:
        lines.append(f'delete("/system/etc/{PSR}");')
    else:
        lines += [
            f'assert(package_extract_file("{PSR}", "/system/etc/{PSR}"));',
            f'set_metadata("/system/etc/{PSR}", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
        ]
    lines += ['unmount("/system");', 'ui_print("Complete. Reboot Android manually.");']
    return ('\n'.join(lines) + '\n').encode()


def package(name, payload, updater):
    entries = {**payload, UPDATER: updater}
    path = OUT / name
    with zipfile.ZipFile(path, 'w') as z:
        for key, data in entries.items():
            info = zipfile.ZipInfo(key)
            info.create_system = 3
            mode = 0o755 if key == UPDATER else 0o644
            info.external_attr = (0o100000 | mode) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    with zipfile.ZipFile(path) as z:
        if z.testzip() is not None or set(z.namelist()) != set(entries):
            raise ValueError(f'Invalid ZIP: {path}')
        for key, data in entries.items():
            if z.read(key) != data:
                raise ValueError(f'Payload mismatch: {key}')
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library', type=Path, help='User-built v3 library; omit for rollback only')
    parser.add_argument('--sha256', help='Expected SHA-256 of the user-built v3 library')
    args = parser.parse_args()
    if bool(args.library) != bool(args.sha256):
        parser.error('--library and --sha256 must be provided together')
    built = None
    if args.library:
        built = checked(args.library, args.sha256)
        if (built[:5] != b'\x7fELF\x01' or built[18:20] != b'\x28\x00' or
                b'CSR diagnostic v3: bounded PS loader, protected keys, 115200/no-flow' not in built):
            raise ValueError('Expected v3 ARM32 library with the diagnostic marker')
    original = checked(BASE / 'backup/libbt-vendor.so.orig',
                       'e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556')
    reference = checked(BASE / 'artifacts/PSConfig_7820_rev26.original.psr',
                        '783b4bac0e63e4d945e486985f81e89cc11cf8679445adccf954c49f32e4b599')
    updater = checked(BASE / 'build/update-binary',
                      'da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640')
    # Retain all bytes except the single address assignment.
    # The original reference remains unchanged; no address value is printed.
    lines = reference.splitlines(keepends=True)
    assignment = re.compile(rb'^\s*&([0-9a-fA-F]+)\s*=')
    protected = {0x0001}
    removed = []
    kept = []
    for line in lines:
        match = assignment.match(line)
        if match and int(match[1], 16) in protected:
            removed.append(int(match[1], 16))
        else:
            kept.append(line)
    if len(removed) != 1 or set(removed) != protected:
        raise ValueError('Expected exactly one PSKEY_BDADDR assignment')
    filtered = b''.join(kept)
    active = re.findall(rb'^\s*&[0-9a-fA-F]+\s*=', filtered, re.M)
    if len(active) != 76:
        raise ValueError('Expected exactly 76 remaining PS assignments')
    OUT.mkdir(parents=True, exist_ok=True)
    derivative = OUT / 'PSConfig_7820_rev26.v3-no-bdaddr.psr'
    derivative.write_bytes(filtered)
    outputs = []
    if built is not None:
        outputs.append(package('kylessopen-libbt-vendor-v3-diagnostic-install.zip',
                               {LIB: built, PSR: filtered, SCRIPT: script()}, updater))
    rollback = package('kylessopen-libbt-vendor-v3-diagnostic-rollback.zip',
                       {LIB: original, SCRIPT: script(rollback=True)}, updater)
    outputs += [rollback, derivative]
    manifest = OUT / 'SHA256SUMS-v3-diagnostic'
    manifest.write_text(''.join(f'{digest(p.read_bytes())}  {p.name}\n' for p in outputs))
    print(manifest.read_text(), end='')


if __name__ == '__main__':
    main()
