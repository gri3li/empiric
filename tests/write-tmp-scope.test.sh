# tmp is a scope as any other: a graph with it is mounted, it is not there
# without a node, and its nodes are saved.
. "$(dirname "$0")/lib/lib.sh"
echo 'node { name: "tmp/x" op: "NoOp" }' >"$WORK/tmp.pbtxt"
start "$WORK/tmp.pbtxt"
expect "$(names "$VFS/nodes/tmp")" "x.pbtxt" "nodes/tmp/"
expect_ok put "$VFS/nodes/tmp/y.pbtxt" 'op: "NoOp" input: "^tmp/x"'
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "NoOp" input: "^tmp/x"'
grep -q 'name: "tmp/y"' "$GRAPH" || fail "tmp/y is not saved"
expect_ok rm "$VFS/nodes/tmp/x.pbtxt" "$VFS/nodes/tmp/y.pbtxt"
[ ! -e "$VFS/nodes/tmp" ] || fail "nodes/tmp/ is there with no node"
