#!/usr/bin/env python3
"""Package prepared boot and widget artifacts only; never installs anything."""
import hashlib
import json
import subprocess
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def sha(data):
    return hashlib.sha256(data).hexdigest()


def archive(path, files):
    with ZipFile(path, 'w', ZIP_DEFLATED) as z:
        for name, data in files.items():
            entry = ZipInfo(name)
            entry.compress_type = ZIP_DEFLATED
            entry.external_attr = (0o100755 if name.endswith(('update-binary','.sh')) or name=='busybox' else 0o100644)<<16
            z.writestr(entry, data)
    with ZipFile(path) as z:
        assert z.testzip() is None
        assert 'META-INF/com/google/android/update-binary' in z.namelist()
        assert z.read('META-INF/com/google/android/updater-script').startswith(b'ui_print("NothingnessN");')


def main():
    repo = Path(__file__).resolve().parent.parent
    root = Path.home()/'kylessopen-artifacts/usb-boot-20261218'
    report = json.loads((root/'evidence/boot-verification.json').read_text())
    original = (root/'boot-device-original-partition.img').read_bytes()
    patched = (root/'boot-usb-ramdisk-only.img').read_bytes()
    assert sha(original)==report['device_partition_sha256']
    assert sha(patched)==report['repacked_sha256']
    with ZipFile(repo/'kylessopen-wifi-t19.zip') as z:
        updater = z.read('META-INF/com/google/android/update-binary')
    assert sha(updater)=='da4f75db55ab60d966bb0748b019d6021ab87adcc0397891dc1c054581044640'
    busybox = (root/'recovery-busybox').read_bytes()
    assert sha(busybox)=='cc6a7bd9246e7a36121f982b3f38ac199d88edab547513689cd6adfc4c03077e'
    for action, payload in [('install',patched),('rollback',original)]:
        expected = sha(original) if action=='install' else sha(patched)
        payload_hash = sha(payload)
        script = '''#!/sbin/sh
set -eu
bb=/tmp/kylessopen-usb-boot-busybox
target=/dev/block/mmcblk0p8
[ -b "$target" ]
[ "$(cat /sys/class/block/mmcblk0p8/dev)" = 179:8 ]
[ "$(cat /sys/class/block/mmcblk0p8/size)" = 24576 ]
# The running recovery must independently declare this exact boot block.
"$bb" awk '$1 == "/boot" && $2 == "emmc" && $3 == "/dev/block/mmcblk0p8" { ok=1 }
 $1 == "/dev/block/mmcblk0p8" && $2 == "/boot" && $3 == "emmc" { ok=1 }
 END { exit !ok }' /etc/recovery.fstab
hash() { "$bb" sha256sum "$1" | "$bb" awk '{print $1}'; }
current=$(hash "$target")
[ "$current" = "EXPECTED" ]
[ "$(hash /tmp/kylessopen-usb-boot-payload.img)" = "PAYLOAD" ]
# Abort if /sdcard is unavailable; never flash before a verified backup.
[ -d /sdcard ]
"$bb" mkdir -p /sdcard/kylessopen-boot-backups
backup=/sdcard/kylessopen-boot-backups/boot-$current-$("$bb" date +%Y%m%dT%H%M%S)-ACTION.img
[ ! -e "$backup" ]
"$bb" dd if="$target" of="$backup" bs=4096
[ "$(hash "$backup")" = "$current" ]
"$bb" sha256sum "$backup" > "$backup.sha256"
"$bb" sync
# Fixed block target above, guarded by fstab, device numbers, size and hash.
"$bb" dd if=/tmp/kylessopen-usb-boot-payload.img of="$target" bs=4096 conv=fsync
"$bb" sync
[ "$(hash "$target")" = "PAYLOAD" ]
'''.replace('EXPECTED',expected).replace('PAYLOAD',payload_hash).replace('ACTION',action)
        script_path = root/(action+'-boot.sh')
        script_path.write_text(script)
        subprocess.run(['bash','-n',str(script_path)],check=True)
        edify = '''ui_print("NothingnessN");
assert(getprop("ro.product.device") == "kylessopen");
ui_print("Verified target required: /dev/block/mmcblk0p8 (boot, 12 MiB)");
assert(package_extract_file("busybox", "/tmp/kylessopen-usb-boot-busybox"));
set_metadata("/tmp/kylessopen-usb-boot-busybox", "uid", 0, "gid", 0, "mode", 0755);
assert(package_extract_file("boot.img", "/tmp/kylessopen-usb-boot-payload.img"));
assert(package_extract_file("flash-boot.sh", "/tmp/kylessopen-usb-flash-boot.sh"));
assert(run_program("/sbin/sh", "/tmp/kylessopen-usb-flash-boot.sh") == 0);
ui_print("Boot written and hash verified. Backup: /sdcard/kylessopen-boot-backups/");
ui_print("Reboot manually only when ready. No automatic reboot.");
'''
        archive(root/f'kylessopen-usb-boot-{action}.zip', {
            'META-INF/com/google/android/update-binary':updater,
            'META-INF/com/google/android/updater-script':edify.encode(),
            'flash-boot.sh':script.encode(),'busybox':busybox,'boot.img':payload})
    widgets = Path.home()/'kylessopen-artifacts/app-widgets-20261218'
    widgets.mkdir(exist_ok=True)
    xml = (repo/'device/samsung/kylessopen/configs/permissions/android.software.app_widgets.xml').read_bytes()
    dest='/system/etc/permissions/android.software.app_widgets.xml'
    for action in ('install','rollback'):
        edify = '''ui_print("NothingnessN");
assert(getprop("ro.product.device") == "kylessopen");
assert(is_mounted("/system") || mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system"));
'''
        if action=='install':
            edify += f'assert(package_extract_file("android.software.app_widgets.xml", "{dest}"));\n'
            edify += f'set_metadata("{dest}", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");\n'
        else:
            edify += f'delete("{dest}");\n'
        edify += 'unmount("/system");\nui_print("Reboot Android manually for widget feature/service changes.");\n'
        files={'META-INF/com/google/android/update-binary':updater,
               'META-INF/com/google/android/updater-script':edify.encode()}
        if action=='install':
            files['android.software.app_widgets.xml']=xml
        archive(widgets/f'kylessopen-app-widgets-{action}.zip',files)
    manifest=[]
    for folder in (root, widgets):
        for p in sorted(folder.iterdir()):
            if p.is_file() and p.suffix in ('.img','.zip','.zImage'):
                manifest.append(f'{sha(p.read_bytes())}  {p.relative_to(Path.home()/"kylessopen-artifacts")}')
    (root/'SHA256SUMS').write_text('\n'.join(manifest)+'\n')
    print('\n'.join(manifest))


if __name__ == '__main__':
    main()
