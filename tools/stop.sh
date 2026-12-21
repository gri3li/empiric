#!/bin/sh
# Stop empiricd started by tools/start.sh, with `empiric mount down`: it
# unmounts and exits, and this returns after its end. A mount left by an
# empiricd that died is unmounted too. Run it in the container or on Linux.
# usage: tools/stop.sh [dir]    /tmp/vfs without an argument
set -eu

# Absolute before the cd, without realpath: a mount whose empiricd died
# cannot be looked into.
dir=${1:-/tmp/vfs}
case $dir in
/*) ;;
*) dir=$PWD/$dir ;;
esac
cd "$(dirname "$0")/.."
exec build/bin/empiric mount down "$dir"
