# touch sets the time of a node, of a body too, which is not a change of the
# graph: the file is not written. It lasts until the end of the mount: then the
# nodes have the time of the file again.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cp -p "$GRAPH" "$WORK/before"
cd "$VFS"
for node in nodes/y.pbtxt library/SquareOf/nodes/mul.pbtxt; do
    expect_ok touch -d '2020-01-02 03:04:05 UTC' $node
    expect "$(stat -c %Y $node)" "1577934245" "the mtime of $node"
done
expect "$(stat -c %Y nodes/x.pbtxt)" "$(stat -c %Y "$GRAPH")" "the mtime of x"
cmp -s "$GRAPH" "$WORK/before" || fail "touch changed the graph file"
expect "$(stat -c '%Y %i' "$GRAPH")" "$(stat -c %Y "$WORK/before") $(stat -c %i "$GRAPH")" "the graph file after touch"
expect_ok "$EMPIRIC" node ch nodes/x.pbtxt --device /cpu:0
expect "$(stat -c %Y nodes/y.pbtxt)" "1577934245" "the mtime of y after a change of x"
cd "$WORK"
stop
cp "$GRAPH" "$WORK/saved.pbtxt"
start "$WORK/saved.pbtxt"
expect "$(stat -c %Y "$VFS/nodes/y.pbtxt")" "$(stat -c %Y "$GRAPH")" "the mtime of y after a restart"
