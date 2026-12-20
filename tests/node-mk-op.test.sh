# empiric node mk of an op TensorFlow does not know is refused as a node is,
# exit 1, not as a command line, and names the ops near its name.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "no op matmul in TensorFlow
hint: did you mean MatMul?" "$EMPIRIC" node mk nodes/z.pbtxt matmul
case $out in
*--attr*) fail "the error names --attr: '$out'" ;;
esac
code=0
"$EMPIRIC" node mk nodes/z.pbtxt NoSuchOp 2>/dev/null || code=$?
expect "$code" "1" "the exit code"
[ ! -e nodes/z.pbtxt ] || fail "a node of no op has a file"
