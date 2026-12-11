#!/bin/sh
# Build tfvfs and mount it. Run it in the container or on Linux.
# usage: tool/mount.sh [dir]    /tmp/vfs without an argument
set -eu
cd "$(dirname "$0")/.."

dir=${1:-/tmp/vfs}
make build
mkdir -p "$dir"
./build/bin/tfvfs "$dir"
echo "mounted at $dir"
