# rm of a resource destroys its value; the node and the file stay.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
on_server w/assign
expect_ok rm "$VFS/resources/w"
expect_error "No data available" cat "$VFS/resources/w"
expect "$(names "$VFS/resources")" "dense v w" "resources/"
expect "$(field "$VFS/nodes/w.pbtxt" op)" "VarHandleOp" "the node w"
