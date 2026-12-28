#!/bin/bash
SYS_PATH="/sys/kernel/mynflist/value"
IP_DEFAULT_ALLOWED="127.0.0.1"

# defs
test_connectivity_single() {
    local ip="$1"
    local ip_allowed="${2-${IP_DEFAULT_ALLOWED}}"
    echo "Testing w/o ban"
    ping -q -c 1 -W 2 "$ip" >/dev/null
    ping -q -c 1 -W 2 "$ip_allowed" >/dev/null
    echo "Testing with ban"
    echo "$ip" > "$SYS_PATH"
    ! ping -q -c 1 -W 2 "$ip" >/dev/null
    ping -q -c 1 -W 2 "$ip_allowed" >/dev/null
    echo "Testing w/o ban again"
    echo "" > "$SYS_PATH"
    ping -q -c 1 -W 2 "$ip" >/dev/null
    ping -q -c 1 -W 2 "$ip_allowed" >/dev/null
}

set -e

test_connectivity_single 127.0.0.2
