#!/bin/sh
# Build tfvfs and mount a graph. Run it in the container or on Linux.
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
./build/bin/tfvfs "${graph:-example/mul.pbtxt}" "$dir"
echo "mounted at $dir"
