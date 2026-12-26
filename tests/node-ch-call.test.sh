# A node that calls a function of the library changes as any other: empiric
# node ch keeps its op, and a write of its file can call another function of
# the same signature, which is how a module changes. Both check it with the
# functions of the graph, which a scratch graph of TensorFlow does not know.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" node ch nodes/y.pbtxt --comment 'y is the square of x.'
expect "$(sed -n 3p nodes/y.pbtxt)" "# y is the square of x." "the comment of the call"
expect_ok "$EMPIRIC" node ch nodes/y.pbtxt --input 0=x
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "9" "SquareOf of 3"

expect_ok "$EMPIRIC" fn mk library/Same --input x:float --output y:float --ret y=x
sed 's/op: "SquareOf"/op: "Same"/' nodes/y.pbtxt >"$WORK/y"
grep -q 'op: "Same"' "$WORK/y" || fail "the test did not change the op: $(cat "$WORK/y")"
expect_ok cp "$WORK/y" nodes/y.pbtxt
expect "$("$EMPIRIC" node show --field op nodes/y.pbtxt)" "Same" "the op after the write"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "3" "Same of 3"
cd /
