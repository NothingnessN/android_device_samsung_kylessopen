#!/system/bin/sh
# Reversible runtime validation; no block-device or /system writes.
# All changes disappear on reboot except files in the private state directory.
set -eu
state=/data/local/tmp/kyvalidation-20261217
case "${1:-}" in
apply)
    [ "$(id -u)" = 0 ] || exit 1
    [ ! -e "$state" ] || { echo 'Existing state; refuse to replace rollback'; exit 1; }
    umask 077
    mkdir "$state"
    echo '#!/system/bin/sh' > "$state/rollback.sh"
    echo 'set -u' >> "$state/rollback.sh"
    for node in /dev/smdcntl* /dev/oncrpc/*; do
        [ -e "$node" ] || continue
        stat -c 'chown %u:%g %n; chmod %a %n' "$node" >> "$state/rollback.sh"
        chown radio:radio "$node"
        chmod 0660 "$node"
    done
    for pair in /data/local/tmp/ky-ril-v6.so:/system/lib/libril.so \
        /data/local/tmp/kybt206696.so:/system/lib/libbt-vendor.so \
        /data/local/tmp/kycamsh216937.so:/system/lib/libcamsh.so; do
        src=${pair%:*}; dst=${pair#*:}
        [ -f "$src" ] && [ -f "$dst" ] || exit 1
        mount -o bind "$src" "$dst"
        printf 'umount %s\n' "$dst" >> "$state/rollback.sh"
    done
    # RIL restarts only; never touch modem storage or reboot the handset.
    setprop ctl.restart qmuxd
    setprop ctl.restart ril-daemon
    setprop ctl.restart media
    printf 'setprop ctl.restart qmuxd\nsetprop ctl.restart ril-daemon\nsetprop ctl.restart media\n' >> "$state/rollback.sh"
    chmod 0700 "$state/rollback.sh"
    date > "$state/applied.txt"
    echo "Runtime changes recorded in $state; rollback: sh $state/rollback.sh"
    ;;
*) echo 'Usage: sh kyunit.sh apply'; exit 2 ;;
esac
