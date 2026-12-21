# empiric node mk refuses an input of no node.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "no node nope" "$EMPIRIC" node mk nodes/z.pbtxt Mul --input y --input nope
