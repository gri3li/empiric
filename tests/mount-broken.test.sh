# A graph TensorFlow does not accept is mounted as any other, so it can be
# mended there: a node of an op that is not there does not stop the changes of
# the others, nor its own rename.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/unknown-op.pbtxt
expect "$(field "$VFS/nodes/a.pbtxt" op)" "NoSuchOp" "the op of a"
expect_ok put "$VFS/nodes/b.pbtxt" 'op: "NoOp" input: "^a"'
expect_ok mv "$VFS/nodes/a.pbtxt" "$VFS/nodes/c.pbtxt"
expect "$(field "$VFS/nodes/b.pbtxt" input)" "^c" "the input of b"
expect_error "nodes/c.pbtxt: no op or function NoSuchOp" "$EMPIRIC" check "$VFS"
expect_ok put "$VFS/nodes/c.pbtxt" 'op: "NoOp"'
expect_ok "$EMPIRIC" check "$VFS"
