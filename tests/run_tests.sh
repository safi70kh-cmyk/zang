#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

check_output() {
    file="$1"
    expected="$2"
    ./zang "$file" >"$TMP/out.txt"
    printf '%s\n' "$expected" >"$TMP/expected.txt"
    if ! diff -u "$TMP/expected.txt" "$TMP/out.txt"; then
        echo "FAIL: $file" >&2
        exit 1
    fi
    echo "PASS: $file"
}

check_output examples/hello.zng 'Welcome to Zang!
16
True'
check_output examples/math.zng '30
1
30
-15
True
True
True
False'
check_output examples/math_test.zng 'False'
check_output examples/logical.zng 'True
False
False
True
True
True'

echo 'All current language smoke tests passed.'
