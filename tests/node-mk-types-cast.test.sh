# empiric node mk of an input of the wrong type, the output of an op with no
# dtype, says to cast it.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[1 2]'
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Square -i c
expect_error "hint: a Cast of it: empiric node mk nodes/s_float.pbtxt Cast -i s -a DstT=float" "$EMPIRIC" node mk nodes/m.pbtxt Mul -i x -i s
