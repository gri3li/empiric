#!/bin/sh
# usage: tools/check.sh
#
# Check before a commit: the build gives no warnings, clangd finds no errors in
# the changed files, the code is formatted (tools/format.sh), clang-tidy finds
# nothing (tools/lint.sh), and the tests of tests/ pass. Exits 1 at the first
# check that fails.
#
# Run it in the container. Without clangd, which empiric-base has not, that step
# is skipped.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

echo "== build"
log=$(mktemp)
trap 'rm -f "$log"' EXIT
make build >"$log" 2>&1 || { cat "$log"; exit 1; }
cat "$log"
if grep -q 'warning:' "$log"; then
    echo "$0: the build gives warnings" >&2
    exit 1
fi

echo "== clangd"
files=
if ! command -v clangd >/dev/null; then
    echo "skipped: no clangd in this image"
else
    files=$( (git diff --name-only HEAD; git ls-files --others --exclude-standard) \
        | grep -E '\.(cc|h)$' | sort -u || true)
fi
for file in $files; do
    [ -f "$file" ] || continue
    out=$(clangd --check="$file" 2>&1 || true)
    # A failed tweak, such as DefineOutline in a header, is no error, nor is
    # the URI it fails to resolve first: a header with no implementation file.
    errors=$(echo "$out" | grep -E '^E\[' | grep -v -e 'tweak:' \
        -e 'Failed to resolve URI : Scheme must be provided in URI: $' || true)
    if [ -n "$errors" ]; then
        echo "$file:" >&2
        echo "$errors" >&2
        exit 1
    fi
    echo "$file: 0 errors"
done

echo "== format"
tools/format.sh --check
echo "== lint"
tools/lint.sh

echo "== tests"
tools/test.sh
echo "== ok"
