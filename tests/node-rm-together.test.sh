# empiric node rm of a node with the nodes that take it removes them all,
# those first.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node rm nodes/x.pbtxt nodes/y.pbtxt
expect "$(names nodes)" "tmp w.pbtxt" "the nodes left"
