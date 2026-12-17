#!/bin/bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "Usage: $0 <launcher-package> <settings-package> [output-dir]" >&2
    exit 2
fi

launcher=$1
settings=$2
out=${3:-/tmp/opencode/kylessopen-hwc-ab-$(date +%Y%m%d-%H%M%S)}
mkdir -p "$out"
command -v adb >/dev/null
adb get-state >/dev/null
trap 'adb shell setprop debug.kyle.hwc 0 >/dev/null 2>&1 || true' EXIT

if [[ $(adb shell settings get global bluetooth_on | tr -d '\r') != 0 ]]; then
    echo "Turn Bluetooth off before A/B/A measurement." >&2
    exit 1
fi
if [[ $(adb shell settings get system screen_brightness_mode | tr -d '\r') != 0 ]]; then
    echo "Set a fixed manual brightness before A/B/A measurement." >&2
    exit 1
fi
brightness=$(adb shell settings get system screen_brightness | tr -d '\r')

swipe_workload() {
    local i
    for i in $(seq 1 12); do
        adb shell input swipe 240 680 240 220 350 >/dev/null
        adb shell input swipe 240 220 240 680 350 >/dev/null
    done
}

capture_case() {
    local app=$1
    local mode=$2
    local tag=$3
    local dir="$out/$app-$tag"
    mkdir -p "$dir"

    adb shell setprop debug.kyle.hwc "$mode"
    adb shell dumpsys gfxinfo "$app" reset >/dev/null
    if [[ "$app" == "$launcher" ]]; then
        adb shell input keyevent KEYCODE_HOME >/dev/null
    else
        adb shell monkey -p "$app" 1 >/dev/null
    fi
    sleep 3
    adb shell dumpsys SurfaceFlinger > "$dir/surfaceflinger-before.txt"
    adb shell dumpsys cpuinfo > "$dir/cpuinfo-before.txt"
    adb shell top -n 1 > "$dir/top-before.txt" 2>&1 || true
    swipe_workload
    adb shell dumpsys gfxinfo "$app" framestats > "$dir/gfxinfo-framestats.txt"
    adb shell dumpsys meminfo "$app" > "$dir/meminfo.txt"
    adb shell cat /proc/meminfo > "$dir/proc-meminfo.txt"
    adb shell top -n 1 > "$dir/top-after.txt" 2>&1 || true
    adb shell dumpsys cpuinfo > "$dir/cpuinfo-after.txt"
    adb shell dumpsys SurfaceFlinger > "$dir/surfaceflinger-after.txt"
    adb shell logcat -d -s kylessopen-hwc:E > "$dir/hwc-errors.txt"

    if [[ "$mode" == 1 ]]; then
        before=$(sed -n 's/.*lost_frames=\([0-9][0-9]*\).*/\1/p' \
            "$dir/surfaceflinger-before.txt" | tail -1)
        after=$(sed -n 's/.*lost_frames=\([0-9][0-9]*\).*/\1/p' \
            "$dir/surfaceflinger-after.txt" | tail -1)
        if [[ -z "$before" || -z "$after" || "$after" -gt "$before" ]]; then
            echo "HWC lost frames during $app/$tag; stopping A/B/A and restoring property off." >&2
            return 1
        fi
    fi
}

for app in "$launcher" "$settings"; do
    capture_case "$app" 0 A1
    capture_case "$app" 1 B
    capture_case "$app" 0 A2
done

adb shell setprop debug.kyle.hwc 0
final_brightness=$(adb shell settings get system screen_brightness | tr -d '\r')
if [[ "$final_brightness" != "$brightness" ]]; then
    echo "Brightness changed during measurement ($brightness -> $final_brightness). Results are invalid." >&2
    exit 1
fi
cat > "$out/README.txt" <<'EOF'
This directory contains raw device logs and must remain outside Git.
The workload uses the same 12 up/down swipe pairs in each A/B/A run.
Check each gfxinfo framestats file for at least 120 valid frames before comparing.
Use HWC dump deltas for eligible/cpu_copies/cpu_copy_time_ns; their ratio is the
in-path CPU copy time including genlock. Record median, p90, missed frames,
CPU/top, process meminfo, and /proc/meminfo. Repeat if A1 and A2 materially drift.
EOF
echo "Measurement files: $out"

python3 - "$out" <<'PY'
import csv
import glob
import math
import os
import sys

root = sys.argv[1]
print("app_run,valid_frames,median_ms,p90_ms,missed_over_16_67ms,eligible,cpu_copies,mean_copy_ms")
valid_runs = 0
for path in sorted(glob.glob(os.path.join(root, "*", "gfxinfo-framestats.txt"))):
    lines = open(path, encoding="utf-8", errors="replace").read().splitlines()
    rows = []
    header = None
    in_data = False
    for line in lines:
        if line.strip() == "---PROFILEDATA---":
            in_data = True
            continue
        if not in_data:
            continue
        fields = next(csv.reader([line]))
        if "FrameCompleted" in fields and "IntendedVsync" in fields:
            header = fields
            continue
        if header and len(fields) == len(header):
            row = dict(zip(header, fields))
            try:
                start = int(row["IntendedVsync"])
                done = int(row["FrameCompleted"])
                if start > 0 and done > start:
                    rows.append((done - start) / 1e6)
            except (ValueError, KeyError):
                pass
    ordered = sorted(rows)
    if ordered:
        valid_runs += len(ordered) >= 120
        median = ordered[(len(ordered) - 1) // 2]
        p90 = ordered[max(0, math.ceil(len(ordered) * .9) - 1)]
        missed = sum(value > 16.67 for value in ordered)
        app_run = os.path.basename(os.path.dirname(path))
        sf_before = open(os.path.join(os.path.dirname(path), "surfaceflinger-before.txt"),
                         encoding="utf-8", errors="replace").read()
        sf_after = open(os.path.join(os.path.dirname(path), "surfaceflinger-after.txt"),
                        encoding="utf-8", errors="replace").read()
        def counter(text, name):
            match = __import__("re").search(rf"{name}=(\d+)", text)
            return int(match.group(1)) if match else 0
        eligible = max(0, counter(sf_after, "eligible") - counter(sf_before, "eligible"))
        copies = max(0, counter(sf_after, "cpu_copies") - counter(sf_before, "cpu_copies"))
        elapsed = max(0, counter(sf_after, "cpu_copy_time_ns") -
                      counter(sf_before, "cpu_copy_time_ns"))
        mean_copy = f"{elapsed / copies / 1e6:.3f}" if copies else "NA"
        print(f"{app_run},{len(ordered)},{median:.3f},{p90:.3f},{missed},{eligible},{copies},{mean_copy}")
    else:
        print(f"{os.path.basename(os.path.dirname(path))},0,NA,NA,NA,0,0,NA")
if valid_runs != 6:
    print(f"A/B/A invalid: only {valid_runs}/6 runs contain at least 120 valid frames.", file=sys.stderr)
    sys.exit(1)
PY
