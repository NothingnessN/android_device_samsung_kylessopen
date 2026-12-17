#!/bin/sh
set -eu

HANDOFF=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
MODE=apply
if [ "${1:-}" = "--verify" ]; then
    MODE=verify
    shift
fi
TOP=${1:-$(pwd)}
TOP=$(CDPATH= cd -- "$TOP" && pwd)

# Project, expected base commit, patch path relative to the handoff tree.
entries='bionic 3a461fe0e6c0686a76f17ad3d37127293be543c8 system-patches/replay/bionic.patch
frameworks/av 779361abc2ace8edf7e84170498a3980599087eb frameworks-patches/replay/frameworks-av.patch
frameworks/base 78b1d2c8752a0749e5745d93a80182ddf1bd54af frameworks-patches/replay/frameworks-base.patch
frameworks/native b58cb7c4adf7b1754bab68a959df03a71d431cb3 frameworks-patches/replay/frameworks-native.patch
hardware/libhardware_legacy 1f27ca88dc332eecf1dda3a6dc1afcdef6591e78 system-patches/replay/hardware-libhardware-legacy.patch
hardware/ril f29d36b6b5430d3974b1857f8438d924c2f16a86 system-patches/replay/hardware-ril.patch
packages/apps/Browser 76c91f25cf95405f3e583b07ee5670a418824de0 system-patches/replay/packages-browser.patch
packages/apps/Camera2 fdd23c8b0c827970d17654125a1f5880b4fe7624 system-patches/replay/packages-camera2.patch
packages/apps/Gallery2 adf279a9164d4aa4b8e6979173a3dbc523e4f4ba system-patches/replay/packages-gallery2.patch
packages/apps/Settings 86ff4bfe103bdb38c4926374b2b5d47e69801acf system-patches/replay/packages-settings.patch
packages/apps/Snap 1c1f74bf890bbc3fcd493c631f4ba1c4e79ef5e2 system-patches/replay/packages-snap.patch
system/bt ad7555c9d783be7e360de0edf114f3da8da70b5f system-patches/replay/system-bt.patch
system/core b4d2495b2bfbe47341cbbe43008ade12d61bee4a system-patches/replay/system-core.patch
system/netd a178f137f9ab96f79b9c676983036b0c2143b61e system-patches/replay/system-netd.patch
system/vold 1674b6b7976c2faadf87ea6672c8172ff26d4571 system-patches/replay/system-vold.patch
build 6790849aa542d63814e87bc2f5d64fab4c8ff94b system-patches/replay/build-releasetools-nothingnessn.patch'

# Validate every project and patch before changing any checkout.
printf '%s\n' "$entries" | while read -r project base patch; do
    [ -n "$project" ] || continue
    repo="$TOP/$project"
    git -C "$repo" rev-parse --git-dir >/dev/null 2>&1 || {
        echo "Missing git project: $project" >&2
        exit 1
    }
    actual=$(git -C "$repo" rev-parse HEAD)
    [ "$actual" = "$base" ] || {
        echo "$project base mismatch: expected $base, got $actual" >&2
        exit 1
    }
    if [ "$MODE" = verify ]; then
        if git -C "$repo" apply --reverse --check "$HANDOFF/$patch" >/dev/null 2>&1; then
            printf 'APPLIED %s\n' "$project"
        elif git -C "$repo" apply --check "$HANDOFF/$patch" >/dev/null 2>&1; then
            printf 'READY %s\n' "$project"
        else
            echo "Patch does not match current source: $project ($patch)" >&2
            exit 1
        fi
    else
        [ -z "$(git -C "$repo" status --porcelain)" ] || {
            echo "$project is dirty; snapshot replay requires a clean checkout" >&2
            exit 1
        }
        git -C "$repo" apply --check "$HANDOFF/$patch"
    fi
done

if [ "$MODE" = verify ]; then
    exit 0
fi

printf '%s\n' "$entries" | while read -r project base patch; do
    [ -n "$project" ] || continue
    git -C "$TOP/$project" apply "$HANDOFF/$patch"
    printf 'Applied %s\n' "$patch"
done
