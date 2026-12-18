#!/usr/bin/env bash
# Copy and patch reviewed inputs outside /srv; only Docker build out is writable.
set -euo pipefail
task_repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
task_root=${KYLESSOPEN_ARTIFACTS:-$HOME/kylessopen-artifacts}/bt-classic-v4
task_tree="$task_root/build/tree"
mkdir -p "$task_root/backup" "$task_tree/system/bt/device/src" "$task_tree/system/bt/stack/btm" "$task_tree/system/bt/stack/l2cap" "$task_tree/system/bt/bta/ag"
task_rollback="$task_root/backup/bluetooth.default.so.pre-v4"
# The previous L2CAP build, not the original ROM library. Never relabel it.
if [ ! -e "$task_rollback" ]; then
  cp -- "${KY_EVIDENCE_ROOT:-$HOME/ky-evidence}/bt-snoop-round-20261218/baseline/bluetooth.default.so" "$task_rollback"
fi
printf '%s  %s\n' 81976166e00bdcb7a9ad442e912ecdc5d7760497bd98a11c3c01e5e82666de02 "$task_rollback" | sha256sum --check --status
# Reconstruct the reviewed files from Git, without relying on local /srv edits.
# In particular, 0006 was previously applied directly to the live L2CAP file.
task_bt=/srv/android/cm13/system/bt
task_base=ad7555c9d783be7e360de0edf114f3da8da70b5f
test "$(git -C "$task_bt" rev-parse HEAD)" = "$task_base"
while read -r task_relative; do
  git -C "$task_bt" show "$task_base:$task_relative" > "$task_tree/system/bt/$task_relative"
done <<'INPUTS'
device/src/controller.c
stack/btm/btm_ble_privacy.c
stack/l2cap/l2c_utils.c
bta/ag/bta_ag_cmd.c
INPUTS
patch --batch --fuzz=0 -d "$task_tree/system/bt" -p1 < "$task_repo/system-patches/replay/system-bt.patch"
patch --batch --fuzz=0 -d "$task_tree" -p1 < "$task_repo/system-patches/0006-kylessopen-classic-l2cap-ble-guard.patch"
patch --batch --fuzz=0 -d "$task_tree" -p1 < "$task_repo/system-patches/0007-csr-classic-event-mask-and-privacy-guard.patch"
sha256sum "$task_tree/system/bt/device/src/controller.c" "$task_tree/system/bt/stack/btm/btm_ble_privacy.c" "$task_tree/system/bt/stack/l2cap/l2c_utils.c" "$task_tree/system/bt/bta/ag/bta_ag_cmd.c" > "$task_root/build/SOURCE-SHA256"
docker run --rm -u "$(id -u):$(id -g)" \
  -e HOME=/srv/android/home -e USER=builder \
  -e CCACHE_DIR=/srv/android/cm13/out/.ccache \
  --mount type=bind,src=/srv/android,dst=/srv/android,readonly \
  --mount type=bind,src=/srv/android/cm13/out,dst=/srv/android/cm13/out \
  --mount "type=bind,src=$task_tree/system/bt/device/src/controller.c,dst=/srv/android/cm13/system/bt/device/src/controller.c,readonly" \
  --mount "type=bind,src=$task_tree/system/bt/stack/btm/btm_ble_privacy.c,dst=/srv/android/cm13/system/bt/stack/btm/btm_ble_privacy.c,readonly" \
  --mount "type=bind,src=$task_tree/system/bt/stack/l2cap/l2c_utils.c,dst=/srv/android/cm13/system/bt/stack/l2cap/l2c_utils.c,readonly" \
  --mount "type=bind,src=$task_tree/system/bt/bta/ag/bta_ag_cmd.c,dst=/srv/android/cm13/system/bt/bta/ag/bta_ag_cmd.c,readonly" \
  -w /srv/android/cm13 cm13build:14.04 bash -lc \
  'set -e; source build/envsetup.sh && lunch cm_kylessopen-userdebug && mmm system/bt -j2'
task_built=/srv/android/cm13/out/target/product/kylessopen/system/lib/hw/bluetooth.default.so
mkdir -p "$task_root/artifacts"
cp -- "$task_built" "$task_root/artifacts/bluetooth.default.so"
python3 "$task_repo/tools/package-bt-classic-v4.py" --library "$task_root/artifacts/bluetooth.default.so"
