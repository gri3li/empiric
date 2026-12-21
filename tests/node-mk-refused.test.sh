# empiric node mk prints why TensorFlow refuses a node, and writes nothing.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=1'
expect_error "z: inputs disagree on T: y is float, c is int32" "$EMPIRIC" node mk nodes/z.pbtxt AddN --input y --input c
[ ! -e nodes/z.pbtxt ] || fail "a refused node has a file"
