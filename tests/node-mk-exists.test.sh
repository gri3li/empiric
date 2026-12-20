# empiric node mk does not replace a node.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "the node exists" "$EMPIRIC" node mk nodes/y.pbtxt Mul -i x -i w
