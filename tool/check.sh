#!/bin/sh
# Check before a commit: the build gives no warnings, clangd finds no errors in
# the changed files, and tfvfsd mounts example/mul.pbtxt and exits 0 on
# SIGTERM. Run it in the container. Without clangd, which tfvfs-base has not,
# that step is skipped.
# usage: tool/check.sh
set -eu
cd "$(dirname "$0")/.."

echo "== build"
log=$(mktemp)
dir=$(mktemp -d)
trap 'rm -rf "$log" "$dir"' EXIT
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
    # A failed tweak, such as DefineOutline in a header, is no error.
    errors=$(echo "$out" | grep -E '^E\[' | grep -v 'tweak:' || true)
    if [ -n "$errors" ]; then
        echo "$file:" >&2
        echo "$errors" >&2
        exit 1
    fi
    echo "$file: 0 errors"
done

echo "== mount"
build/bin/tfvfsd --graph example/mul.pbtxt --mountpoint "$dir" --port 2490 2>"$log" &
pid=$!
while ! mountpoint -q "$dir"; do
    kill -0 "$pid" 2>/dev/null || { cat "$log" >&2; exit 1; }
    sleep 0.05
done
op=$(sed -n 's/^op: "\(.*\)"$/\1/p' "$dir/nodes/y.pbtxt")
kill "$pid"
code=0
wait "$pid" || code=$?
if [ "$op" != Mul ] || [ "$code" != 0 ]; then
    echo "$0: the op of nodes/y.pbtxt is '$op', exit code $code" >&2
    exit 1
fi
echo "the op of nodes/y.pbtxt is Mul, exit code 0"
echo "== ok"
