# A function is made by mkdir, set by its file, renamed with its calls and
# removed by rmdir.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
lib=$VFS/library
expect_ok mkdir "$lib/Twice"
expect "$(names "$lib")" "SquareOf Twice" "library/ with Twice"
expect_ok put "$lib/Twice/function.pbtxt" 'signature {
  name: "ignored"
  input_arg { name: "x" type: DT_FLOAT }
  output_arg { name: "y" type: DT_FLOAT }
}
ret { key: "y" value: "x" }'
grep -q 'name: "Twice"' "$lib/Twice/function.pbtxt" || fail "the name is not of the path"
expect_ok put "$lib/Twice/function.pbtxt" 'signature { input_arg { name: "x" type: DT_FLOAT } output_arg { name: "y" type: DT_FLOAT } }
ret { key: "y" value: "add:z:0" }'
# The ret may come before its node.
expect_error "library/Twice/function.pbtxt: ret: no node add" "$EMPIRIC" check "$VFS"
expect_ok put "$lib/Twice/nodes/add.pbtxt" 'op: "AddV2" input: "x" input: "x" attr { key: "T" value { type: DT_FLOAT } }'
expect_ok "$EMPIRIC" check "$VFS"
expect_error "Operation not permitted" rm "$lib/Twice/function.pbtxt"
expect_error "Operation not permitted" rmdir "$lib/Twice/nodes"
expect_error "Directory not empty" rmdir "$lib/Twice"
expect_ok rm "$lib/Twice/nodes/add.pbtxt"
expect_ok rmdir "$lib/Twice"
expect "$(names "$lib")" "SquareOf" "library/ without Twice"
expect_error "mv: cannot" mv "$lib/SquareOf" "$lib/Square"
expect_log "Square is an op of TensorFlow"
expect_error "File exists" mkdir "$lib/MatMul"
expect_ok mv "$lib/SquareOf" "$lib/Sq"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Sq" "the op of y"
expect "$(names "$lib")" "Sq" "library/ after the move"
expect_error "File exists" mkdir "$lib/Sq"
