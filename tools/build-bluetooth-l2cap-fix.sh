#!/usr/bin/env bash
# Build the classic-Bluetooth L2CAP guard against the reviewed /srv source.
# No device action, flash or reboot.
set -euo pipefail
task_repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
task_artifacts=${KYLESSOPEN_ARTIFACTS:-$HOME/kylessopen-artifacts}/bt-stack-fix
task_source=/srv/android/cm13/system/bt/stack/l2cap/l2c_utils.c
task_source_copy="$task_artifacts/build/l2c_utils.c"
task_built=/srv/android/cm13/out/target/product/kylessopen/system/lib/hw/bluetooth.default.so
task_expected_source=7da2bc1432373ea542fedba0ccf1bc93a2c835f70c866a6cd3c2e676a4c9d05b
task_expected_original=0b1a5de70a10c5c1f3f554e5cf06413c602663ede5b4bf544e6345eea3cb4dea
mkdir -p "$task_artifacts/build" "$task_artifacts/artifacts"
[ -f "$task_source" ] || { echo "ERROR: missing source: $task_source" >&2; exit 1; }
[ -d /srv/android/cm13/out ] || { echo "ERROR: missing /srv build output" >&2; exit 1; }
printf '%s  %s\n' "$task_expected_original" "$task_artifacts/backup/bluetooth.default.so.orig" | sha256sum --check --status
cp -- "$task_source" "$task_source_copy"
printf '%s  %s\n' "$task_expected_source" "$task_source_copy" | sha256sum --check --status || {
  echo "ERROR: source differs from reviewed classic L2CAP guard" >&2; exit 1;
}
docker run --rm \
  -u "$(id -u):$(id -g)" \
  -e HOME=/srv/android/home -e USER=builder \
  -e CCACHE_DIR=/srv/android/cm13/out/.ccache \
  -v /srv/android:/srv/android:ro \
  -v /srv/android/cm13/out:/srv/android/cm13/out \
  -v "$task_source_copy:/srv/android/cm13/system/bt/stack/l2cap/l2c_utils.c:ro" \
  -w /srv/android/cm13 \
  cm13build:14.04 bash -lc \
  'set -e; source build/envsetup.sh && lunch cm_kylessopen-userdebug && mmm system/bt -j2'
task_sum=$(sha256sum "$task_built")
printf '%s\n' "$task_sum"
python3 "$task_repo/tools/package-bluetooth-l2cap-fix.py" \
  --library "$task_built" --sha256 "${task_sum%% *}"
