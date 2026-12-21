#!/bin/sh
# Build the commands and start empiricd in the background with
# `empiric mount up`: it mounts a graph at a directory and runs a server of
# TensorFlow. Returns when the graph is mounted. The log is next to the
# directory, <dir>.log. tools/stop.sh stops it. The options after the directory
# go to empiric mount up, such as --listen or --log-level debug. Run it in the
# container or on Linux.
# empiricd saves every change to the graph file. Without a graph, it starts on a
# copy of tools/data/mul.pbtxt at <dir>.pbtxt, made anew, so the example stays.
# usage: tools/start.sh [graph [dir [option...]]]    a copy of tools/data/mul.pbtxt at /tmp/vfs
set -eu

# The paths of the arguments are from here, before the cd.
graph=
[ $# -ge 1 ] && graph=$(realpath "$1")
dir=${2:-/tmp/vfs}
[ $# -gt 2 ] && shift 2 || set --
# -m of realpath: the directory may be missing, mount up --mkdir makes it.
dir=$(realpath -m "$dir")
cd "$(dirname "$0")/.."

make build
if [ -z "$graph" ]; then
    # Not over the graph of a running empiricd: the copy would replace it.
    if build/bin/empiric mount show "$dir" >/dev/null 2>&1; then
        echo "$0: empiricd already runs at $dir" >&2
        exit 1
    fi
    graph=$dir.pbtxt
    cp tools/data/mul.pbtxt "$graph"
fi
# A new log each time, as the one of a start.
: >"$dir.log"
exec build/bin/empiric mount up --mkdir --log-file "$dir.log" "$@" "$graph" "$dir"
