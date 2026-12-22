# Text in UTF-8, such as Russian, is saved to the graph file as it is, not as
# octal escapes: the comment of a node of a body, which is bytes, and the
# description of a signature, which is a string. Bytes that are not UTF-8,
# such as a binary string of a tensor, stay escaped, so the file stays UTF-8.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" node ch library/SquareOf/nodes/mul.pbtxt --comment 'Квадрат: x на x.'
sed 's/^  name: "SquareOf"$/&\n  description: "Квадрат числа."/' library/SquareOf/function.pbtxt >"$WORK/function.pbtxt"
grep -q 'Квадрат числа' "$WORK/function.pbtxt" || fail "no description to write: $(cat "$WORK/function.pbtxt")"
cat "$WORK/function.pbtxt" >library/SquareOf/function.pbtxt
printf '%s\n' 'node {' '  op: "Const"' '  attr { key: "dtype" value { type: DT_STRING } }' \
    '  attr { key: "value" value { tensor { dtype: DT_STRING tensor_shape { } string_val: "\377" } } }' \
    '}' >nodes/b.pbtxt

grep -q 'Квадрат: x на x\.' "$GRAPH" || fail "the comment is not as written: $(grep -n mul -A 8 "$GRAPH")"
grep -q 'description: "Квадрат числа\."' "$GRAPH" || fail "the description is not as written"
grep -q 'string_val: "\\377"' "$GRAPH" || fail "the binary string is not escaped: $(grep string_val "$GRAPH")"
grep -q '\\320' "$GRAPH" && fail "octal escapes of UTF-8 are left: $(grep -n '\\320' "$GRAPH")"
grep -q 'description: "Квадрат числа\."' library/SquareOf/function.pbtxt ||
    fail "function.pbtxt shows the description escaped"
grep -q 'description: "Квадрат числа\."' graph.pbtxt || fail "graph.pbtxt shows the description escaped"
