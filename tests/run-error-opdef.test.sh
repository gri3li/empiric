# An error of TensorFlow about a node has no OpDef after it, "; NodeDef: ...
# Op<...>", hundreds of characters.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "r: Value for attr 'Tshape' of float is not in the list of allowed values: int32, int64" "$EMPIRIC" node mk nodes/r.pbtxt Reshape --input x --input x
case $out in
*"Op<"* | *"NodeDef"*) fail "the error has the OpDef: '$out'" ;;
esac
