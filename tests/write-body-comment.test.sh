# The comment of a node of a body is lines of # above its node_def, as for a
# node of the graph: in the saved file and in graph.pbtxt, without the
# attribute _comment. So it outlives a write of all of graph.pbtxt. An older
# file with the attribute _comment is still read, and saved with lines of #.
. "$(dirname "$0")/lib/lib.sh"
sed 's/^      attr { key: "T" value { type: DT_FLOAT } }$/&\n      attr { key: "_comment" value { s: "Old." } }/' \
    tests/data/square.pbtxt >"$WORK/old.pbtxt"
grep -q '"Old."' "$WORK/old.pbtxt" || fail "the test did not add the old comment"
start "$WORK/old.pbtxt"
cd "$VFS"
body=library/SquareOf/nodes/mul.pbtxt
expect "$(sed -n 1p $body)" "# Old." "the comment of an older file"

expect_ok "$EMPIRIC" node ch $body --comment 'Квадрат.' --comment 'Two.'
expect "$(grep -B2 '^    node_def {$' "$GRAPH" | head -n 2)" "$(printf '%s\n' '    # Квадрат.' '    # Two.')" \
    "the comment in the saved file"
grep -q '_comment' "$GRAPH" && fail "the saved file has the attribute _comment"
expect "$(grep -B2 '^    node_def {$' graph.pbtxt | head -n 2)" "$(printf '%s\n' '    # Квадрат.' '    # Two.')" \
    "the comment in graph.pbtxt"

cat graph.pbtxt >"$WORK/again"
expect_ok cp "$WORK/again" graph.pbtxt
expect "$(sed -n 1,2p $body)" "$(printf '%s\n' '# Квадрат.' '# Two.')" "the comment after a write of graph.pbtxt"
expect "$(cat graph.pbtxt)" "$(cat "$WORK/again")" "graph.pbtxt written back as read"
cd /
