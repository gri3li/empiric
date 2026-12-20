# Writing graph.pbtxt replaces the whole graph.
. "$(dirname "$0")/lib/lib.sh"
start
cat "$VFS/graph.pbtxt" >"$WORK/graph"
echo 'node { name: "q" op: "Identity" input: "y" attr { key: "T" value { type: DT_FLOAT } } }' >>"$WORK/graph"
expect_ok cp "$WORK/graph" "$VFS/graph.pbtxt"
expect "$(names "$VFS/nodes")" "q.pbtxt tmp w.pbtxt x.pbtxt y.pbtxt" "nodes/"
