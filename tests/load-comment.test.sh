# The lines of # right above a node of the graph file are its comment, and a
# change saves them so.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(sed -n 3p "$VFS/nodes/x.pbtxt")" "# y = x * w" "the comment of x, from the file"
printf '%s\n' '# y is x times w.' 'op: "Mul" input: "x" input: "w"' >"$WORK/y"
expect_ok cp "$WORK/y" "$VFS/nodes/y.pbtxt"
grep -q '^# y = x \* w$' "$GRAPH" || fail "the saved file has no comment of x"
grep -q '^# y is x times w.$' "$GRAPH" || fail "the saved file has no comment of y"
grep -q '_comment' "$GRAPH" && fail "the saved file has the attribute _comment"
true
