PROC_PATH="/proc/myproc"

test_read_write() {
    local string="asdqwe213"
    echo "$string" > "$PROC_PATH"
    local got="$(cat "$PROC_PATH")"
    [[ "$string" == "$got" ]]
}

test_read_write_overflow() {
    local string="asdqwe213kjajkagkajkgkjgadhfgkhsdjkgljk"
    echo "$string" > "$PROC_PATH" || echo "Caught write exception"
    local got="$(cat "$PROC_PATH")"
    [[ "$string" != "$got" ]]
}

set -e

test_read_write
test_read_write_overflow
