# The graph file is read as graph.pbtxt: the lines of # right above a node are
# its comment. A change saves it as graph.pbtxt reads, comments and all, and
# the times of the nodes, which graph.pbtxt does not show.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(sed -n 3p "$VFS/nodes/x.pbtxt")" "# y = x * w" "the comment of x, from the file"
printf '%s\n' '# y is x times w.' 'op: "Mul" input: "x" input: "w"' >"$WORK/y"
expect_ok cp "$WORK/y" "$VFS/nodes/y.pbtxt"
grep -v 'key: "_[bmc]time"' "$GRAPH" >"$WORK/untimed"
cmp -s "$WORK/untimed" "$VFS/graph.pbtxt" || fail "the saved file is not graph.pbtxt: $(diff "$WORK/untimed" "$VFS/graph.pbtxt")"
grep -q '^# y is x times w.$' "$GRAPH" || fail "the saved file has no comment of y"
grep -q '_comment' "$GRAPH" && fail "the saved file has the attribute _comment"
true
