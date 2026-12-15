#!/bin/sh
# Build empiricd and start it in the background: it mounts a graph at a directory
# and runs a server of TensorFlow. Returns when the graph is mounted. The pid
# and the log are next to the directory: <dir>.pid, <dir>.log. tool/stop.sh
# stops it. The options after the directory go to empiricd, such as --listen
# or -v. Run it in the container or on Linux.
# empiricd saves every change to the graph file. Without a graph, it starts on a
# copy of example/mul.pbtxt at <dir>.pbtxt, made anew, so the example stays.
# usage: tool/start.sh [graph [dir [option...]]]    a copy of example/mul.pbtxt at /tmp/vfs
set -eu

# The paths of the arguments are from here, before the cd.
graph=
[ $# -ge 1 ] && graph=$(realpath "$1")
dir=${2:-/tmp/vfs}
[ $# -gt 2 ] && shift 2 || set --
mkdir -p "$dir"
dir=$(realpath "$dir")
cd "$(dirname "$0")/.."

if [ -f "$dir.pid" ] && kill -0 "$(cat "$dir.pid")" 2>/dev/null; then
    echo "$0: empiricd $(cat "$dir.pid") already runs at $dir" >&2
    exit 1
fi

if [ -z "$graph" ]; then
    graph=$dir.pbtxt
    cp example/mul.pbtxt "$graph"
fi

make build
# Its own session: the end of this terminal does not stop it.
setsid build/bin/empiricd "$graph" "$dir" "$@" \
    </dev/null >"$dir.log" 2>&1 &
pid=$!
echo "$pid" >"$dir.pid"

while ! mountpoint -q "$dir"; do
    if ! kill -0 "$pid" 2>/dev/null; then
        rm -f "$dir.pid"
        cat "$dir.log" >&2
        echo "$0: empiricd did not start" >&2
        exit 1
    fi
    sleep 0.1
done
echo "empiricd $pid: $graph at $dir, $(cat "$dir/server"), log $dir.log"
