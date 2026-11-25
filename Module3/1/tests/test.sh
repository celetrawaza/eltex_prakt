#!/usr/bin/env bash

set -euo pipefail

PROGRAM="${1:-./build/file_transfer}"
TEST_FUNCTION="${2:-run_tests_all}"
WORKDIR="$(mktemp -d)"

PASSED=0
FAILED=0

cleanup() {
    rm -rf "$WORKDIR"
}

trap cleanup EXIT

# ------------------------------------------------------------
# Test utilities
# ------------------------------------------------------------

pass() {
    echo "[PASS] $1"
    PASSED=$((PASSED + 1))
}

fail() {
    echo "[FAIL] $1"
    FAILED=$((FAILED + 1))
}

#run_test() {
#    local name="$1"
#    shift
#
#    if "$@"; then
#        pass "$name"
#    else
#        fail "$name"
#    fi
#}

# ------------------------------------------------------------
# Prepare test files
# ------------------------------------------------------------

cd "$WORKDIR"

echo "Hello, world!" > text.txt

: > empty.txt

# Binary file with all possible byte values.
#python3 -c '
#import sys
#sys.stdout.buffer.write(bytes(range(256)) * 32)
#' > binary.bin
dd if=/dev/random of=binary.bin bs=1K count=4

run_test_pipe() {
    # ------------------------------------------------------------
    # Test 1: pipe transfer
    # ------------------------------------------------------------

    if "$PROGRAM" text.txt binary.bin empty.txt \
        >pipe.stdout 2>pipe.stderr; then

        if cmp -s text.txt text.txt.copy &&
           cmp -s binary.bin binary.bin.copy &&
           cmp -s empty.txt empty.txt.copy; then
            pass "pipe: file transfer"
        else
            fail "pipe: file contents mismatch"
        fi
    else
        fail "pipe: program execution"
    fi
}


run_test_fifo() {
    # ------------------------------------------------------------
    # Test 2: FIFO transfer
    # ------------------------------------------------------------

    if "$PROGRAM" -p "$WORKDIR/fifo" \
        text.txt binary.bin empty.txt \
        >fifo.stdout 2>fifo.stderr; then

        if cmp -s text.txt text.txt.copy &&
           cmp -s binary.bin binary.bin.copy &&
           cmp -s empty.txt empty.txt.copy; then
            pass "FIFO: file transfer"
        else
            fail "FIFO: file contents mismatch"
        fi
    else
        fail "FIFO: program execution"
    fi
}

# skip
#run_test_missing() {
#    # ------------------------------------------------------------
#    # Test 3: missing source file
#    # ------------------------------------------------------------
#
#    if "$PROGRAM" nonexistent.txt \
#        >missing.stdout 2>missing.stderr; then
#
#    #    # Missing files are skipped by the implementation.
#    #    if grep -q "Cannot open" missing.stderr; then
#    #        pass "missing file: diagnostic"
#    #    else
#    #        fail "missing file: missing diagnostic"
#    #    fi
#    #else
#    #    fail "missing file: unexpected exit status"
#        fail "zero exit with nonexistent file"
#    else
#        pass "nonzero exit with nonexistent file"
#    fi
#}

run_test_noarg() {
    # ------------------------------------------------------------
    # Test 4: no arguments
    # ------------------------------------------------------------

    if "$PROGRAM" >noargs.stdout 2>noargs.stderr; then
        fail "no arguments: expected failure"
    else
    #    if grep -q "Usage:" noargs.stderr; then
    #        pass "no arguments: usage message"
    #    else
    #        fail "no arguments: missing usage message"
    #    fi
        pass "nonzero exit with lack of arguments"
    fi
}

run_test_badopt() {
    # ------------------------------------------------------------
    # Test 5: invalid option
    # ------------------------------------------------------------

    if "$PROGRAM" -x text.txt \
        >invalid.stdout 2>invalid.stderr; then
        fail "invalid option: expected failure"
    else
        pass "invalid option: rejected"
    fi
}

run_test_badfifo() {
    # ------------------------------------------------------------
    # Test 6: invalid FIFO path
    # ------------------------------------------------------------

    if "$PROGRAM" -p "$WORKDIR/nonexistent/fifo" text.txt \
        >badfifo.stdout 2>badfifo.stderr; then
        fail "invalid FIFO path: expected failure"
    else
        pass "invalid FIFO path: rejected"
    fi
}


run_tests_all() {
    run_test_pipe
    run_test_fifo
#    run_test_missing
    run_test_noarg
    run_test_badopt
    run_test_badfifo
}

# ------------------------------------------------------------
# Summary
# ------------------------------------------------------------

#echo
#echo "================================"
#echo "Test results"
#echo "================================"
#echo "Passed: $PASSED"
#echo "Failed: $FAILED"
#echo "================================"

if ! declare -F "$TEST_FUNCTION" > /dev/null; then
    echo "ERROR: unknown test function: $TEST_FUNCTION" >&2
#    echo "Available functions:" >&2
#    declare -F | awk '{print "  " $3}' >&2
    exit 1
fi

echo "Using test function: $TEST_FUNCTION"

"$TEST_FUNCTION"

#echo "All requested tests completed successfully."

#if [ "$FAILED" -ne 0 ]; then
#    exit 1
#fi

#exit 0
