#!/bin/sh
# Unmount tfvfsd; it exits then.
# usage: tool/umount.sh [dir]    /tmp/vfs without an argument
set -eu
fusermount3 -u "${1:-/tmp/vfs}"
