DEVICE_PATH="/dev/mychardev"

test_read_write() {
    local string="asdqwe213"
    echo "$string" > "$DEVICE_PATH"
    local got="$(cat "$DEVICE_PATH")"
    [[ "$string" == "$got" ]]
}

test_read_write_overflow() {
    local string="asdqwe213kjajkagkajkgkjgadhfgkhsdjkgljk"
    echo "$string" > "$DEVICE_PATH" || echo "Caught write exception"
    local got="$(cat "$DEVICE_PATH")"
    [[ "$string" != "$got" ]]
}

set -e

test_read_write
test_read_write_overflow
