# SIGTERM unmounts, and empiricd exits 0.
. "$(dirname "$0")/lib/lib.sh"
start
code=0
stop || code=$?
expect "$code" "0" "the exit code"
! mountpoint -q "$VFS" || fail "still mounted"
