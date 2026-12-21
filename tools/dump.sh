#!/bin/sh
# Print a mounted tree as text, to compare with diff: a directory as `path/`, a
# link as `path -> target`, a file as `== path` and its text (or the error of
# reading it), sorted by path.
# usage: tools/dump.sh [dir]    /tmp/vfs without an argument
set -eu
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
