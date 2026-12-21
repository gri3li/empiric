#!/bin/sh
# usage: scripts/dump-tree.sh [dir]
#
# Print a mounted tree as text, to compare with diff: a directory as `path/`, a
# link as `path -> target`, a file as `== path` and its text (or the error of
# reading it), sorted by path.
#
#   dir   the mount: /tmp/vfs by default
#
# Run it in the container or on Linux.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "${1:-/tmp/vfs}"

find . | LC_ALL=C sort | while IFS= read -r path; do
    if [ -L "$path" ]; then
        echo "$path -> $(readlink "$path")"
    elif [ -d "$path" ]; then
        echo "$path/"
    else
        echo "== $path"
        # A file that cannot be read, such as a resource with no value, shows
        # the error in its place, and the rest goes on.
        cat "$path" 2>&1 || true
    fi
done
