#!/bin/sh
# usage: scripts/mount-up.sh [graph [dir [option...]]]
#
# Build the commands and start empiricd in the background with
# `empiric mount up --mkdir`: it mounts a graph at a directory and runs a
# server of TensorFlow. Returns when the graph is mounted.
# scripts/mount-down.sh stops it.
#
#   graph    the graph file: empiricd saves every change to it. By default a
#            copy of scripts/data/mul.pbtxt at <dir>.pbtxt, made anew, so the
#            example stays
#   dir      the mount: /tmp/vfs by default, created if missing
#   option   options of empiric mount up, such as --listen 127.0.0.1:2300 or
#            --log-level debug
#
# The log is next to the directory, <dir>.log. Run it in the container or on
# Linux.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac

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
    cp scripts/data/mul.pbtxt "$graph"
fi
# A new log each time, as the one of a start.
: >"$dir.log"
exec build/bin/empiric mount up --mkdir --log-file "$dir.log" "$@" "$graph" "$dir"
