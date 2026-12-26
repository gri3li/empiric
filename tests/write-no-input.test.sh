# A node may be written before its input: it is saved, without the attributes
# that the input tells, and gets them once the input is there, in the graph and
# in a body.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
expect_ok put "$VFS/nodes/e.pbtxt" 'op: "Neg" input: "later"'
grep -q 'input: "later"' "$GRAPH" || fail "e is not saved"
grep -q 'key: "T"' "$VFS/nodes/e.pbtxt" && fail "e has a T that nothing tells"
expect_ok put "$VFS/nodes/later.pbtxt" 'op: "Identity" input: "x"'
grep -q 'key: "T" value { type: DT_FLOAT }' "$VFS/nodes/e.pbtxt" || fail "e has no T: $(cat "$VFS/nodes/e.pbtxt")"
expect "$("$EMPIRIC" node run "$VFS/nodes/e.pbtxt" --input x=3)" "-3" "e"
body=$VFS/library/SquareOf/nodes
expect_ok put "$body/e.pbtxt" 'op: "Neg" input: "later:output:0"'
expect_ok put "$body/later.pbtxt" 'op: "Identity" input: "x"'
grep -q 'key: "T" value { type: DT_FLOAT }' "$body/e.pbtxt" || fail "e of the body has no T"
expect_ok "$EMPIRIC" check "$VFS"
