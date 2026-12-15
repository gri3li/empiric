# empiric node mk prints why TensorFlow refuses a node, and writes nothing.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=1'
expect_error "passed int32 expected float" "$EMPIRIC" node mk nodes/z.pbtxt AddN -i y -i c
[ ! -e nodes/z.pbtxt ] || fail "a refused node has a file"
