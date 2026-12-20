# A written node gets the attributes TensorFlow infers from its inputs.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "AddN" input: "y" input: "w"'
grep -q 'key: "N"' "$VFS/nodes/z.pbtxt" || fail "z has no N"
grep -q 'key: "T"' "$VFS/nodes/z.pbtxt" || fail "z has no T"
