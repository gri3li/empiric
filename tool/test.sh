#!/bin/sh
# Builds the commands and runs the tests of tests/, each in a shell of its own,
# with a port of its own from 2700. Prints the output of a test that fails. Run
# it in the container or on Linux.
# usage: tool/test.sh [test...]    every tests/*.test.sh without an argument
# A test is named as its file, with or without tests/ and .test.sh: rm-busy.
set -eu
cd "$(dirname "$0")/.."

make build >/dev/null
[ $# -gt 0 ] || set -- tests/*.test.sh

port=2700
passed=0
failed=0
out=$(mktemp)
for arg in "$@"; do
    name=$(basename "$arg" .test.sh)
    test=tests/$name.test.sh
    [ -f "$test" ] || { echo "$0: no test $arg" >&2; exit 2; }
    if TEST_PORT=$port sh "$test" >"$out" 2>&1; then
        echo "ok    $name"
        passed=$((passed + 1))
    else
        echo "FAIL  $name"
        sed 's/^/      /' "$out"
        failed=$((failed + 1))
    fi
    port=$((port + 1))
done
rm -f "$out"
echo "$passed passed, $failed failed"
[ "$failed" = 0 ]
