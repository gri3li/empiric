# empiric node mk of inputs of two types names them, without the OpDef of
# TensorFlow, and points to the Const to change, the first input or not.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[[1 2] [3 4]]'
expect_ok "$EMPIRIC" node mk nodes/p.pbtxt Placeholder --attr dtype=float
expect_error "m: inputs disagree on T: p is float, c is int32
hint: empiric node ch nodes/c.pbtxt --attr dtype=float" "$EMPIRIC" node mk nodes/m.pbtxt MatMul --input p --input c
case $out in
*"Op<"* | *"NodeDef"*) fail "the error has the OpDef: '$out'" ;;
esac
expect_error "m: inputs disagree on T: c is int32, p is float
hint: empiric node ch nodes/c.pbtxt --attr dtype=float" "$EMPIRIC" node mk nodes/m.pbtxt MatMul --input c --input p
