#!/usr/bin/env python3
"""Package the v4 CSR classic trial and exact pre-v4 rollback outside Git."""
import argparse
import hashlib
import os
from pathlib import Path
import zipfile

ROOT = Path(os.environ.get('KYLESSOPEN_ARTIFACTS', str(Path.home() / 'kylessopen-artifacts')))
BASE = ROOT / 'bt-classic-v4'
PREVIOUS = '81976166e00bdcb7a9ad442e912ecdc5d7760497bd98a11c3c01e5e82666de02'
UPDATER = 'da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640'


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
            digest(built) == PREVIOUS):
        raise ValueError('Expected a changed ARM32 HAL')
    previous = checked(BASE / 'backup/bluetooth.default.so.pre-v4', PREVIOUS)
    updater = checked(ROOT / 'bt-fix/build/update-binary', UPDATER)
    out = BASE / 'artifacts'
    out.mkdir(parents=True, exist_ok=True)
    outputs = []
    for variant, data in [('install', built), ('rollback', previous)]:
        script = '\n'.join([
            'ui_print("NothingnessN");',
            'assert(getprop("ro.product.device") == "kylessopen");',
            'assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));',
            'assert(package_extract_file("bluetooth.default.so", "/system/lib/hw/bluetooth.default.so"));',
            'set_metadata("/system/lib/hw/bluetooth.default.so", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");',
            'unmount("/system");',
            'ui_print("Complete. Reboot Android manually.");', '',
        ]).encode()
        entries = {'bluetooth.default.so': data,
                   'META-INF/com/google/android/updater-script': script,
                   'META-INF/com/google/android/update-binary': updater}
        path = out / f'kylessopen-bt-classic-v4-{variant}.zip'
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
