#!/bin/sh
# usage: scripts/mount-down.sh [dir]
#
# Stop empiricd started by scripts/mount-up.sh, with `empiric mount down`: it
# unmounts and exits, and this returns after its end. A mount left by an
# empiricd that died is unmounted too.
#
#   dir   the mount: /tmp/vfs by default
#
# Run it in the container or on Linux.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac

# Absolute before the cd, without realpath: a mount whose empiricd died
# cannot be looked into.
dir=${1:-/tmp/vfs}
case $dir in
/*) ;;
*) dir=$PWD/$dir ;;
esac
cd "$(dirname "$0")/.."
exec build/bin/empiric mount down "$dir"
