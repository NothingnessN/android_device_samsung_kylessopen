#!/usr/bin/env bash
# Shared user-run Docker build: /srv source read-only, out writable, no device action.
set -euo pipefail
task_repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
task_artifacts=${KYLESSOPEN_ARTIFACTS:-$HOME/kylessopen-artifacts}/bt-fix
task_source="$task_repo/device/samsung/kylessopen/libbt-vendor/bt_hardware.c"
task_built=/srv/android/cm13/out/target/product/kylessopen/system/lib/libbt-vendor.so
task_source_copy="$task_artifacts/build/v3/bt_hardware.c"
task_source_hash="$task_artifacts/build/v3/SOURCE-SHA256"
task_expected_source=5c13e0f317d18648e599004489400f4d58ebb942265bcf58dc951c263a989f64
mkdir -p "$task_artifacts/build/v3" "$task_artifacts/artifacts"
[ -f "$task_source" ] || { echo "ERROR: missing BT source: $task_source" >&2; exit 1; }
[ -d /srv/android/cm13/out ] || {
  echo "ERROR: missing writable build output directory: /srv/android/cm13/out" >&2
  exit 1
}
[ -f "$task_artifacts/backup/libbt-vendor.so.orig" ] || {
  echo "ERROR: missing verified original backup: $task_artifacts/backup/libbt-vendor.so.orig" >&2
  exit 1
}
# Never replace the original backup with an already-patched build output.
printf '%s  %s\n' \
  e966c250a3729d9a867e0308c58f8fe8f9406ac5df2e46d3e69569f51edf7556 \
  "$task_artifacts/backup/libbt-vendor.so.orig" | sha256sum --check --status
cp -- "$task_source" "$task_source_copy"
sha256sum "$task_source_copy" > "$task_source_hash"
printf '%s  %s\n' "$task_expected_source" "$task_source_copy" | sha256sum --check --status || {
  echo "ERROR: BT source hash differs from the reviewed v3 source" >&2
  exit 1
}
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -e HOME=/srv/android/home -e USER=builder \
  -e CCACHE_DIR=/srv/android/cm13/out/.ccache \
  -v /srv/android:/srv/android:ro \
  -v /srv/android/cm13/out:/srv/android/cm13/out \
  -v "$task_artifacts/v3/bt_hardware.c:/srv/android/cm13/device/samsung/kylessopen/libbt-vendor/bt_hardware.c:ro" \
  -w /srv/android/cm13 \
  cm13build:14.04 bash -lc \
  'set -e; source build/envsetup.sh && lunch cm_kylessopen-userdebug && mmm device/samsung/kylessopen/libbt-vendor -j2'
task_sum=$(sha256sum "$task_built")
printf '%s\n' "$task_sum"
python3 "$task_repo/tools/package-bt-test.py" \
  --library "$task_built" --sha256 "${task_sum%% *}"
