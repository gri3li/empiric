#!/bin/sh
# Stop empiricd started by tool/start.sh: SIGTERM, then wait until it unmounts
# and exits. A mount left by a empiricd that died is unmounted too. Run it in the
# container or on Linux.
# usage: tool/stop.sh [dir]    /tmp/vfs without an argument
set -eu

dir=$(realpath "${1:-/tmp/vfs}")

if [ -f "$dir.pid" ]; then
    pid=$(cat "$dir.pid")
    if kill "$pid" 2>/dev/null; then
        tries=0
        while kill -0 "$pid" 2>/dev/null; do
            tries=$((tries + 1))
            if [ "$tries" -gt 100 ]; then
                echo "$0: empiricd $pid did not exit in 10 s" >&2
                exit 1
            fi
            sleep 0.1
        done
        echo "empiricd $pid stopped"
    fi
    rm -f "$dir.pid"
fi
# A mount a dead empiricd left: "Transport endpoint is not connected".
if awk -v dir="$dir" '$2 == dir { found = 1 } END { exit !found }' /proc/mounts; then
    fusermount3 -u "$dir"
    echo "unmounted $dir"
fi
