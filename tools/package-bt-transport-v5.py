#!/usr/bin/env python3
"""Package one vendor-library trial and exact current-vendor rollback."""
import argparse
import hashlib
import os
from pathlib import Path
import zipfile

ROOT = Path(os.environ.get('KYLESSOPEN_ARTIFACTS', str(Path.home() / 'kylessopen-artifacts')))
BASE = ROOT / 'bt-transport-v5'
PREVIOUS = 'beab4278819e0bf271ccf131fe8b45361b4efa87d36cdf084d0ef6e131f3d582'
UPDATER = 'da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640'
MARKER = b'CSR UART trial v5: bounded RAM-only 921600/no-flow'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def checked(path, expected):
    data = path.read_bytes()
    if digest(data) != expected:
        raise ValueError(f'Hash mismatch: {path}')
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library', required=True, type=Path)
    args = parser.parse_args()
    built = args.library.read_bytes()
    if (built[:5] != b'\x7fELF\x01' or built[18:20] != b'\x28\x00' or
            MARKER not in built or digest(built) == PREVIOUS):
        raise ValueError('Expected changed ARM32 UART-trial vendor library')
    previous = checked(BASE / 'backup/libbt-vendor.so.pre-v5', PREVIOUS)
    updater = checked(ROOT / 'bt-fix/build/update-binary', UPDATER)
    script = '\n'.join([
        'ui_print("NothingnessN");',
        'assert(getprop("ro.product.device") == "kylessopen");',
        'assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));',
        'assert(package_extract_file("libbt-vendor.so", "/system/lib/libbt-vendor.so"));',
        'set_metadata("/system/lib/libbt-vendor.so", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
        'unmount("/system");',
        'ui_print("Complete. Reboot Android manually.");', '',
    ]).encode()
    out = BASE / 'artifacts'
    out.mkdir(parents=True, exist_ok=True)
    outputs = []
    for variant, data in [('install', built), ('rollback', previous)]:
        entries = {'libbt-vendor.so': data,
                   'META-INF/com/google/android/updater-script': script,
                   'META-INF/com/google/android/update-binary': updater}
        path = out / f'kylessopen-bt-transport-v5-{variant}.zip'
        with zipfile.ZipFile(path, 'w') as archive:
            for name, content in entries.items():
                info = zipfile.ZipInfo(name)
                info.create_system = 3
                info.external_attr = (0o100000 | (0o755 if name.endswith('update-binary') else 0o644)) << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                archive.writestr(info, content)
        with zipfile.ZipFile(path) as archive:
            assert archive.testzip() is None and set(archive.namelist()) == set(entries)
            for name, content in entries.items():
                assert archive.read(name) == content
        outputs.append(path)
    outputs.append(args.library)
    manifest = out / 'SHA256SUMS'
    manifest.write_text(''.join(f'{digest(p.read_bytes())}  {p.name}\n' for p in outputs))
    print(manifest.read_text(), end='')


if __name__ == '__main__':
    main()
