# A graph TensorFlow does not accept is shown, read-only.
. "$(dirname "$0")/lib.sh"
start test/data/unknown-op.pbtxt
expect_log "the graph is read-only"
expect "$(field "$VFS/nodes/a.pbtxt" op)" "NoSuchOp" "the op of a"
expect_error "Read-only file system" put "$VFS/nodes/b.pbtxt" 'op: "NoOp"'
