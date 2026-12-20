# A graph TensorFlow does not accept is shown, read-only: a WARNING, which -v
# shows.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/unknown-op.pbtxt -v
expect_log "WARNING EMPIRICD   the graph is read-only"
expect "$(field "$VFS/nodes/a.pbtxt" op)" "NoSuchOp" "the op of a"
expect_error "Read-only file system" put "$VFS/nodes/b.pbtxt" 'op: "NoOp"'
