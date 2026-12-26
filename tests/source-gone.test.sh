# A graph file that is gone leaves the mount as it is, and the next change makes
# the file again.
. "$(dirname "$0")/lib/lib.sh"
start
rm "$GRAPH"
expect "$(names "$VFS/nodes")" "w.pbtxt x.pbtxt y.pbtxt" "nodes/"
expect_ok put "$VFS/nodes/n.pbtxt" 'op: "NoOp"'
expect "$(grep -c '^  name:' "$GRAPH")" "4" "the nodes of the file"
