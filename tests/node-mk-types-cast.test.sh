# empiric node mk of an input of the wrong type, the output of an op with no
# dtype, says to cast it.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[1 2]'
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Square --input c
expect_note "m: inputs disagree on T: x is float, s is int32
hint: a Cast of it: empiric node mk nodes/s_float.pbtxt Cast --input s --attr DstT=float" "$EMPIRIC" node mk nodes/m.pbtxt Mul --input x --input s
