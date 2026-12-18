#!/usr/bin/env bash
# One UART-speed trial; read-only /srv inputs and one read-only source bind.
set -euo pipefail
task_repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
task_root=${KYLESSOPEN_ARTIFACTS:-$HOME/kylessopen-artifacts}/bt-transport-v5
task_source="$task_root/build/bt_hardware.c"
mkdir -p "$task_root/build" "$task_root/artifacts"
printf '%s  %s\n' 98f792846c88c76226ed9e14d2d22c920f08066e96941b7231feabb1378cd6ec \
  "$task_repo/device/samsung/kylessopen/libbt-vendor/bt_hardware.c" | sha256sum --check --status
printf '%s  %s\n' beab4278819e0bf271ccf131fe8b45361b4efa87d36cdf084d0ef6e131f3d582 \
  "$task_root/backup/libbt-vendor.so.pre-v5" | sha256sum --check --status
cp -- "$task_repo/device/samsung/kylessopen/libbt-vendor/bt_hardware.c" "$task_source"
patch --batch --fuzz=0 -d "$task_root/build" -p1 < "$task_repo/system-patches/0008-csr-uart-921600-ram-trial.patch"
sha256sum "$task_source" > "$task_root/build/SOURCE-SHA256"
docker run --rm -u "$(id -u):$(id -g)" \
  -e HOME=/srv/android/home -e USER=builder \
  -e CCACHE_DIR=/srv/android/cm13/out/.ccache \
  --mount type=bind,src=/srv/android,dst=/srv/android,readonly \
  --mount type=bind,src=/srv/android/cm13/out,dst=/srv/android/cm13/out \
  --mount "type=bind,src=$task_source,dst=/srv/android/cm13/device/samsung/kylessopen/libbt-vendor/bt_hardware.c,readonly" \
  -w /srv/android/cm13 cm13build:14.04 bash -lc \
  'set -e; source build/envsetup.sh && lunch cm_kylessopen-userdebug && mmm device/samsung/kylessopen/libbt-vendor -j2'
cp -- /srv/android/cm13/out/target/product/kylessopen/system/lib/libbt-vendor.so "$task_root/artifacts/libbt-vendor.so"
python3 "$task_repo/tools/package-bt-transport-v5.py" --library "$task_root/artifacts/libbt-vendor.so"
