SYS_PATH="/sys/kernel/mysys/value"

# defs
trigger_leds() {
    local mask="$1"
    echo "$mask" > "$SYS_PATH"
}

read_sysfs_mask() {
    local scr=0 num=0 cap=0 val

    for f in /sys/class/leds/*::scrolllock/brightness; do
        [ -r "$f" ] || continue
        read -r val < "$f"
        [ "${val:-0}" -gt 0 ] && scr=1
    done

    for f in /sys/class/leds/*::numlock/brightness; do
        [ -r "$f" ] || continue
        read -r val < "$f"
        [ "${val:-0}" -gt 0 ] && num=2
    done

    for f in /sys/class/leds/*::capslock/brightness; do
        [ -r "$f" ] || continue
        read -r val < "$f"
        [ "${val:-0}" -gt 0 ] && cap=4
    done

    echo $((scr | num | cap))
}

# tests
set -e
for mask in {0..7}; do
    echo "Testing mask $mask..."
    trigger_leds "$mask"
    # Небольшая пауза, чтобы драйвер HID/USB успел обновить состояние и sysfs
    sleep 0.15

    actual=$(read_sysfs_mask)

    [ "$actual" -eq "$mask" ]
done

echo "Resetting leds"
trigger_leds 0
actual=$(read_sysfs_mask)
[ "$actual" -eq 0 ]
