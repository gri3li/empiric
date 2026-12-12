#!/bin/sh
# Print a mounted tree as text, to compare with diff: a directory as `path/`, a
# link as `path -> target`, a file as `== path` and its text, sorted by path.
# usage: tool/dump.sh [dir]    /tmp/vfs without an argument
set -eu
cd "${1:-/tmp/vfs}"

find . | LC_ALL=C sort | while IFS= read -r path; do
    if [ -L "$path" ]; then
        echo "$path -> $(readlink "$path")"
    elif [ -d "$path" ]; then
        echo "$path/"
    else
        echo "== $path"
        cat "$path"
    fi
done
