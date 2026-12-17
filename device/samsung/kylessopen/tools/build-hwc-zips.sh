#!/bin/bash
set -euo pipefail

if [[ $# -ne 3 ]]; then
    echo "Usage: $0 /path/to/hwcomposer.msm7x27a.so /path/to/update-binary /tmp/opencode/output-dir" >&2
    exit 2
fi

module=$(realpath "$1")
updater=$(realpath "$2")
outdir=$3
mkdir -p "$outdir"
outdir=$(realpath "$outdir")

readelf -h "$module" | grep -q 'Machine:.*ARM' || {
    echo "HWC module is not an ARM ELF: $module" >&2
    exit 1
}

work=$(mktemp -d /tmp/opencode/hwc-zip.XXXXXX)
trap 'rm -rf "$work"' EXIT

make_package() {
    local name=$1
    local script=$2
    local dir="$work/$name"
    mkdir -p "$dir/META-INF/com/google/android"
    cp "$updater" "$dir/META-INF/com/google/android/update-binary"
    chmod 0755 "$dir/META-INF/com/google/android/update-binary"
    printf '%s\n' "$script" > "$dir/META-INF/com/google/android/updater-script"
    if [[ "$name" == install ]]; then
        cp "$module" "$dir/hwcomposer.msm7x27a.so"
    fi
    (cd "$dir" && zip -q -r "$outdir/kylessopen-hwc-$name.zip" .)
}

install_script='ui_print("NothingnessN");
assert(getprop("ro.product.device") == "kylessopen");
ui_print("Installing GT-S7560 CPU HWC 1.0 (MDP disabled)");
mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system");
package_extract_file("hwcomposer.msm7x27a.so", "/system/lib/hw/hwcomposer.msm7x27a.so");
set_metadata("/system/lib/hw/hwcomposer.msm7x27a.so", "uid", 0, "gid", 0, "mode", 0644, "selabel", "u:object_r:system_file:s0");
unmount("/system");
ui_print("Install complete. Reboot Android, then use debug.kyle.hwc=0/1.");'

rollback_script='ui_print("NothingnessN");
assert(getprop("ro.product.device") == "kylessopen");
ui_print("Removing GT-S7560 CPU HWC 1.0");
mount("ext4", "EMMC", "/dev/block/mmcblk0p16", "/system");
delete("/system/lib/hw/hwcomposer.msm7x27a.so");
unmount("/system");
ui_print("Rollback complete. Reboot Android.");'

make_package install "$install_script"
make_package rollback "$rollback_script"
sha256sum "$outdir/kylessopen-hwc-install.zip" \
          "$outdir/kylessopen-hwc-rollback.zip"
