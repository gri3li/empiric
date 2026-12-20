# A refused change leaves the node and the graph file as they were.
. "$(dirname "$0")/lib/lib.sh"
start
cp "$GRAPH" "$WORK/before"
expect_error "Invalid argument" put "$VFS/nodes/y.pbtxt" 'op: "NoSuchOp"'
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Mul" "the op of y"
cmp -s "$GRAPH" "$WORK/before" || fail "the graph file changed"
