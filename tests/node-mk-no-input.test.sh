# empiric node mk makes a node with an input of no node, and says so.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_note "z: no node nope" "$EMPIRIC" node mk nodes/z.pbtxt Mul --input y --input nope
expect "$(field nodes/z.pbtxt input)" "y nope" "the inputs of z"
