# A change of a node sets its mtime and ctime, and those of graph.pbtxt; the
# other nodes keep theirs. The file of the graph keeps them, graph.pbtxt and
# the node files do not show them.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
before=$(stat -c %Y nodes/y.pbtxt)
sleep 1.1
expect_ok "$EMPIRIC" node ch nodes/w.pbtxt --attr value=5
[ "$(stat -c %Y nodes/w.pbtxt)" -gt "$before" ] || fail "the mtime of w did not change"
[ "$(stat -c %Z nodes/w.pbtxt)" -gt "$before" ] || fail "the ctime of w did not change"
[ "$(stat -c %Y graph.pbtxt)" -gt "$before" ] || fail "the mtime of graph.pbtxt did not change"
expect "$(stat -c %Y nodes/y.pbtxt)" "$before" "the mtime of y"
grep -q '_mtime' "$GRAPH" || fail "the saved file has no times"
grep -q '_mtime' graph.pbtxt nodes/w.pbtxt && fail "a file of the mount shows the times"
true
