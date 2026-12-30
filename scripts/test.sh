#!/bin/sh
# usage: scripts/test.sh [--jobs <n>] [test...]
#
# Run the tests of tests/ on the commands of build/bin/, or those of another
# build, EMPIRIC_BUILD=build/werror for make build WERROR=1, each in a shell of its
# own, several at once; make test builds them first. Prints a line per
# test as it ends, then the output of each test that failed, and exits 1 if
# one did. EMPIRIC_VERSION is the version that build was given, dev by default.
#
#   -j, --jobs <n>   how many at once: one per CPU by default; --jobs 1 runs
#                    them one by one, in order
#   test             the tests to run, named as their files, with or without
#                    tests/ and .test.sh: rm-busy. Every tests/*.test.sh by
#                    default
#
# Each test owns a block of ten ports, from 2700: its own TEST_PORT and the nine
# after it, so tests that run at once never take each other's ports. Needs
# Linux with FUSE, and TensorBoard for the tests of boards.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

jobs=$(nproc 2>/dev/null || echo 4)
case "${1:-}" in
-j | --jobs)
    [ $# -ge 2 ] || { echo "$0: $1 takes a number" >&2; exit 2; }
    jobs=$2
    shift 2
    ;;
--jobs=*)
    jobs=${1#--jobs=}
    shift
    ;;
esac
case $jobs in '' | *[!0-9]* | 0) echo "$0: --jobs $jobs: not a number of jobs" >&2; exit 2 ;; esac

build=${EMPIRIC_BUILD:-build}
for command in empiric empiricd; do
    [ -x "$build/bin/$command" ] || { echo "$0: no $build/bin/$command: run make build first" >&2; exit 2; }
done
[ $# -gt 0 ] || set -- tests/*.test.sh

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT

# A line per test, "<port> <name>", in order; a missing test stops all first.
port=2700
for arg in "$@"; do
    name=$(basename "$arg" .test.sh)
    [ -f "tests/$name.test.sh" ] || { echo "$0: no test $arg" >&2; exit 2; }
    echo "$port $name"
    port=$((port + 10))
done >"$out/list"

# Each worker runs one test, keeps its output and prints one line, short
# enough to be written at once.
xargs -P "$jobs" -n 2 sh -c '
    out=$1 port=$2 name=$3
    if TEST_PORT=$port sh "tests/$name.test.sh" >"$out/$name.log" 2>&1; then
        echo "ok    $name"
    else
        touch "$out/$name.failed"
        echo "FAIL  $name"
    fi
' sh "$out" <"$out/list"

passed=0
failed=0
while read -r port name; do
    if [ -e "$out/$name.failed" ]; then
        failed=$((failed + 1))
        echo "-- $name"
        sed 's/^/      /' "$out/$name.log"
    else
        passed=$((passed + 1))
    fi
done <"$out/list"
echo "$passed passed, $failed failed"
[ "$failed" = 0 ]
