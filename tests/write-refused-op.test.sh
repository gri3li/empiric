# A node of an op that is not there gives EINVAL at close, and is not there.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'op: "NoSuchOp"'
[ ! -e "$VFS/nodes/e.pbtxt" ] || fail "e.pbtxt is there"
expect_log "e: no op or function NoSuchOp"
