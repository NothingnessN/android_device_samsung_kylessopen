#!/system/bin/sh
# Diagnostic only. Never installed by the product makefiles.
# Usage: sh batlog.sh sleep|awake|once [new-output-directory] [seconds]
# sleep: no wake lock; awake: bounded control run, screen controlled by user.
set -u
umask 077
mode=${1:-sleep}
case "$mode" in sleep|awake|once) ;; *) exit 2 ;; esac
out=${2:-/data/local/tmp/batlog-$(date +%s)-$mode}
duration=${3:-28800}
case "$duration" in ''|*[!0-9]*|0) exit 2 ;; esac
if [ "$mode" = awake ] && [ "$duration" -gt 1800 ]; then duration=1800; fi
# Refuse to merge runs or replace previous evidence.
mkdir "$out" || exit 1
echo $$ > "$out/pid"
lock=ky_batlog_control_$$
held=0
cleanup() {
    if [ "$held" = 1 ]; then echo "$lock" > /sys/power/wake_unlock; fi
    date +%s > "$out/stopped.epoch"
}
trap cleanup EXIT
trap 'exit 0' HUP INT TERM
if [ "$mode" = awake ]; then
    [ -w /sys/power/wake_lock ] && [ -w /sys/power/wake_unlock ] || exit 1
    echo "$lock" > /sys/power/wake_lock || exit 1
    held=1
fi
readval() {
    if [ -r "$1" ]; then
        value=$(cat "$1" 2>/dev/null) || value=NA
        [ -n "$value" ] || value=NA
        printf '%s' "$value" | tr '\n,\r' '___'
    else printf NA; fi
}
snapshot() {
    tag=$1
    for file in /proc/wakelocks /sys/kernel/debug/wakeup_sources /proc/interrupts \
        /proc/stat /sys/devices/system/cpu/cpu0/cpufreq/stats/time_in_state; do
        if [ -r "$file" ]; then
            printf '\nFILE %s\n' "$file" >> "$out/counters-$tag.txt"
            cat "$file" >> "$out/counters-$tag.txt" 2>/dev/null
        fi
    done
    dumpsys batterymanager > "$out/battery-$tag.txt" 2>&1
}
start=$(date +%s)
next=$start
boot=$(readval /proc/sys/kernel/random/boot_id)
printf 'mode=%s\nstart=%s\nboot_id=%s\nduration=%s\n' "$mode" "$start" "$boot" "$duration" > "$out/run.txt"
printf 'epoch,uptime_s,capacity,voltage_now_uV,current_now_uA,status,temp_deciC,screen,usb_online,ac_online,wireless_online,charging_source,fg_soc,chg_current_adc,batt_fuel_current,vf_adc,cpu_kHz,boot_id\n' > "$out/samples.csv"
snapshot start
last_s=-1
last_f=-1
count=0
while :; do
    now=$(date +%s)
    up=$(cut -d ' ' -f 1 /proc/uptime)
    screen=$(dumpsys power 2>/dev/null | sed -n 's/.*Display Power: state=//p' | head -n 1)
    [ -n "$screen" ] || screen=UNKNOWN
    printf '%s,%s' "$now" "$up" >> "$out/samples.csv"
    for field in capacity voltage_now current_now status temp; do
        printf ',%s' "$(readval /sys/class/power_supply/battery/$field)" >> "$out/samples.csv"
    done
    printf ',%s' "$screen" >> "$out/samples.csv"
    for supply in usb ac wireless; do
        printf ',%s' "$(readval /sys/class/power_supply/$supply/online)" >> "$out/samples.csv"
    done
    for field in charging_source fg_read_soc chg_current_adc batt_fuel_current batt_vf_adc; do
        printf ',%s' "$(readval /sys/class/power_supply/battery/$field)" >> "$out/samples.csv"
    done
    printf ',%s,%s\n' "$(readval /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq)" "$boot" >> "$out/samples.csv"
    # Non-destructive ring snapshot. Keep only newly timestamped relevant lines.
    # Also keep the complete latest ring in case there is a reset/driver fault.
    dmesg > "$out/dmesg-latest.tmp" 2> "$out/dmesg-error.txt"
    # CM13 toybox has no awk. Compare seconds and fractions separately to
    # avoid overflowing mksh's integer arithmetic on microsecond timestamps.
    max_s=$last_s
    max_f=$last_f
    while IFS= read -r line; do
        case "$line" in *\[*\]*) ;; *) continue ;; esac
        stamp=${line#*\[}
        stamp=${stamp%%\]*}
        stamp=${stamp##* }
        case "$stamp" in *.*) ;; *) continue ;; esac
        sec=${stamp%%.*}
        frac=${stamp#*.}
        case "$sec:$frac" in *[!0-9:]*|:*|*:) continue ;; esac
        if [ "$sec" -gt "$last_s" ] ||
            { [ "$sec" -eq "$last_s" ] && [ "$frac" -gt "$last_f" ]; }; then
            case "$line" in
                *max17048*|*\[BATT\]*|*\[BATTERY\]*|*\[ALERT\]*|\
                *[Ff][Ss][Aa]*|*[Ss]uspend*|*[Rr]esume*|*healthd*|*[Oo]ops*|*[Pp]anic*)
                    printf 'epoch=%s %s\n' "$now" "$line" >> "$out/events.txt" ;;
            esac
        fi
        if [ "$sec" -gt "$max_s" ] ||
            { [ "$sec" -eq "$max_s" ] && [ "$frac" -gt "$max_f" ]; }; then
            max_s=$sec
            max_f=$frac
        fi
    done < "$out/dmesg-latest.tmp"
    last_s=$max_s
    last_f=$max_f
    mv "$out/dmesg-latest.tmp" "$out/dmesg-latest.txt"
    count=$((count + 1))
    if [ $((count % 10)) = 0 ]; then snapshot "$count"; fi
    [ "$mode" != once ] || break
    [ ! -e "$out/STOP" ] || break
    [ $((now - start)) -lt "$duration" ] || break
    # Account for collection time; never catch up with a burst after suspend.
    next=$((next + 30))
    end=$(date +%s)
    if [ "$next" -le "$end" ]; then next=$((end + 30)); fi
    sleep $((next - end))
done
snapshot end
