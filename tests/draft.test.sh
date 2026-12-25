# A file of nodes/ that is not a .pbtxt is a draft: it is read back and listed,
# it is not in the graph, and it goes with rm.
. "$(dirname "$0")/lib/lib.sh"
start
put "$VFS/nodes/y.pbtxt~" "anything"
expect "$(cat "$VFS/nodes/y.pbtxt~")" "anything" "the draft"
echo more >>"$VFS/nodes/y.pbtxt~"
expect "$(cat "$VFS/nodes/y.pbtxt~")" "anything
more" "the draft appended to"
expect "$(names "$VFS/nodes")" "tmp w.pbtxt x.pbtxt y.pbtxt y.pbtxt~" "nodes/"
! grep -q anything "$GRAPH" || fail "the draft is in the graph"
rm "$VFS/nodes/y.pbtxt~"
[ ! -e "$VFS/nodes/y.pbtxt~" ] || fail "the draft is there after rm"
expect_error "Operation not permitted" touch "$VFS/draft"
