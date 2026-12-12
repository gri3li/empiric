#!/bin/sh
# Build tfvfsd and mount a graph, in the foreground: Ctrl+C or tool/umount.sh
# unmounts. Add & to keep the shell. Run it in the container or on Linux.
# usage: tool/mount.sh [graph [dir]]    example/mul.pbtxt at /tmp/vfs by default
set -eu

# The paths of the arguments are from here, before the cd.
graph=
[ $# -ge 1 ] && graph=$(realpath "$1")
dir=${2:-/tmp/vfs}
mkdir -p "$dir"
dir=$(realpath "$dir")
cd "$(dirname "$0")/.."

make build
exec ./build/bin/tfvfsd --graph "${graph:-example/mul.pbtxt}" --mountpoint "$dir"
