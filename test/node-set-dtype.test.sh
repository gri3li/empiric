# empiric node set reads a tensor by the dtype of the node, and says how to
# change it.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr value=1
expect_error "the node is of int32, --attr dtype=... changes it" "$EMPIRIC" node set nodes/c.pbtxt --attr value=1.5
expect_ok "$EMPIRIC" node set nodes/c.pbtxt --attr dtype=float --attr value=1.5
expect "$("$EMPIRIC" node run nodes/c.pbtxt)" "1.5" "the value of c"
