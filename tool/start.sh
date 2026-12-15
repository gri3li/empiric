#!/bin/sh
# Build the commands and start empiricd in the background with
# `empiric mount start`: it mounts a graph at a directory and runs a server of
# TensorFlow. Returns when the graph is mounted. The log is next to the
# directory, <dir>.log. tool/stop.sh stops it. The options after the directory
# go to empiric mount start, such as --listen or --log-level debug. Run it in the
# container or on Linux.
# empiricd saves every change to the graph file. Without a graph, it starts on a
# copy of example/mul.pbtxt at <dir>.pbtxt, made anew, so the example stays.
# usage: tool/start.sh [graph [dir [option...]]]    a copy of example/mul.pbtxt at /tmp/vfs
set -eu

# The paths of the arguments are from here, before the cd.
graph=
[ $# -ge 1 ] && graph=$(realpath "$1")
dir=${2:-/tmp/vfs}
[ $# -gt 2 ] && shift 2 || set --
# -m of realpath: the directory may be missing, mount start --mkdir makes it.
dir=$(realpath -m "$dir")
cd "$(dirname "$0")/.."

make build
if [ -z "$graph" ]; then
    # Not over the graph of a running empiricd: mount start refuses first.
    if build/bin/empiric mount status "$dir" >/dev/null 2>&1; then
        echo "$0: empiricd already runs at $dir" >&2
        exit 1
    fi
    graph=$dir.pbtxt
    cp example/mul.pbtxt "$graph"
fi
# A new log each time, as the one of a start.
: >"$dir.log"
exec build/bin/empiric mount start --mkdir --log-file "$dir.log" "$@" "$graph" "$dir"
