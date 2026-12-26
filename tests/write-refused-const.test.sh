# The type of a Const changed as text, with its value left in the field of the
# old type, is refused: TensorFlow would read the value as 0. empiric check finds
# one in a file, and node ch changes the type and the value.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Operation not permitted" sed -i 's/DT_FLOAT/DT_DOUBLE/' "$VFS/nodes/w.pbtxt"
expect_log "w: value: a tensor of double has its values in double_val, these are in float_val and read as 0"
expect "$("$EMPIRIC" node run "$VFS/nodes/w.pbtxt")" "2" "w after a refusal"
rm -f "$VFS"/nodes/sed*
# The constants first, by node ch; then the rest as text.
"$EMPIRIC" node ch "$VFS/nodes/w.pbtxt" --attr dtype=double >/dev/null 2>&1 || fail "node ch of w"
expect_ok sed -i 's/DT_FLOAT/DT_DOUBLE/' "$VFS"/nodes/*.pbtxt
expect_ok "$EMPIRIC" check "$VFS"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "6" "y of double"
stop
sed 's/DT_FLOAT/DT_DOUBLE/' tests/data/mul.pbtxt >"$WORK/double.pbtxt"
start "$WORK/double.pbtxt"
expect_error "nodes/w.pbtxt: value: a tensor of double has its values in double_val" "$EMPIRIC" check "$VFS"
expect_error "Invalid argument" put "$VFS/nodes/c.pbtxt" 'op: "Const" attr { key: "dtype" value { type: DT_DOUBLE } } attr { key: "value" value { tensor { dtype: DT_FLOAT tensor_shape {} float_val: 2 } } }'
expect_log "c: dtype is double, the value is float"
expect_error "Invalid argument" put "$VFS/nodes/c.pbtxt" 'op: "Const" attr { key: "dtype" value { type: DT_DOUBLE } } attr { key: "value" value { tensor { dtype: DT_DOUBLE tensor_shape {} tensor_content: "\000\000\000@" } } }'
expect_log "c: value: a tensor of double and of its shape has 8 bytes, this one 4"
