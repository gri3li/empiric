# empiric node ch --attr dtype of a Const converts its value, so it does not
# say float and hold int32; a value that is not one of the type is refused.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[[1 2] [3 4]]'
expect_ok "$EMPIRIC" node ch nodes/c.pbtxt --attr dtype=float
grep -q 'dtype: DT_FLOAT' nodes/c.pbtxt || fail "the tensor of c: $(cat nodes/c.pbtxt)"
grep -q 'int_val' nodes/c.pbtxt && fail "c holds ints: $(cat nodes/c.pbtxt)"
expect_ok "$EMPIRIC" node mk nodes/p.pbtxt Placeholder --attr dtype=float
expect_ok "$EMPIRIC" node mk nodes/m.pbtxt MatMul --input p --input c
expect "$("$EMPIRIC" node run nodes/m.pbtxt --input 'p=[[1 0] [0 2]]' | tr '\n' ' ')" "[[1 2]  [6 8]] " "m"
expect_ok "$EMPIRIC" node mk nodes/f.pbtxt Const --attr value=1.5
expect_error "the value 1.5 of the tensor of float is not an int32" "$EMPIRIC" node ch nodes/f.pbtxt --attr dtype=int32
