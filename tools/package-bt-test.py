#!/usr/bin/env python3
"""Package the user's experimental BT build without the reference BD_ADDR key.

Run on the host; reads /srv and writes only /tmp/opencode/bt-fix/artifacts.
The original PSR is retained unchanged. Neither PSR nor binaries belong in git.
"""
import hashlib
from pathlib import Path
import re
import zipfile

BASE = Path('/tmp/opencode/bt-fix')
OUT = BASE / 'artifacts'
SCRIPT = 'META-INF/com/google/android/updater-script'
UPDATER = 'META-INF/com/google/android/update-binary'
LIB = 'libbt-vendor.so'
PSR = 'PSConfig_7820_rev26.psr'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def checked(path, expected):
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
    built = checked(Path('/srv/android/cm13/out/target/product/kylessopen/system/lib') / LIB,
                    'e2d10cdf6ba4fd0d43ca8e8eedd3039d84ac1373e33cabf8249223bd7ebb6a77')
    original = checked(BASE / 'backup/libbt-vendor.so.orig',
                       'e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556')
    reference = checked(OUT / PSR,
                        '783b4bac0e63e4d945e486985f81e89cc11cf8679445adccf954c49f32e4b599')
    updater = checked(Path('/tmp/opencode/kylessopen-apn-data-artifacts/build/update-binary'),
                      'da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640')
    # Preserve every byte except the one active factory-independent address
    # assignment. Do not print or commit its value. Existing loader accepts
    # the remaining 76 assignments without any rebuild of the user's library.
    lines = reference.splitlines(keepends=True)
    address = re.compile(rb'^\s*&0*1\s*=')
    removed = [line for line in lines if address.match(line)]
    if len(removed) != 1:
        raise ValueError('Expected exactly one active PSKEY_BDADDR assignment')
    filtered = b''.join(line for line in lines if not address.match(line))
    active = re.findall(rb'^\s*&[0-9a-fA-F]+\s*=', filtered, re.M)
    if len(active) != 76:
        raise ValueError('Expected 76 remaining PS assignments')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'PSConfig_7820_rev26.no-bdaddr.psr').write_bytes(filtered)
    install = package('kylessopen-libbt-vendor-install-no-bdaddr.zip',
                      {LIB: built, PSR: filtered, SCRIPT: script()}, updater)
    rollback = package('kylessopen-libbt-vendor-rollback-no-bdaddr.zip',
                       {LIB: original, SCRIPT: script(rollback=True)}, updater)
    manifest = OUT / 'SHA256SUMS-no-bdaddr'
    manifest.write_text(''.join(f'{digest(p.read_bytes())}  {p.name}\n' for p in
                               [install, rollback, OUT / 'PSConfig_7820_rev26.no-bdaddr.psr']))
    print(manifest.read_text(), end='')


if __name__ == '__main__':
    main()
