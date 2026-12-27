# A change of a node sets its mtime and ctime, and those of .empiric/graph.pb; the
# other nodes keep theirs, a change of the file by another program too. The times
# are in memory only: the graph file has none.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
before=$(stat -c %Y nodes/y.pbtxt)
sleep 1.1
expect_ok "$EMPIRIC" node ch nodes/w.pbtxt --attr value=5
[ "$(stat -c %Y nodes/w.pbtxt)" -gt "$before" ] || fail "the mtime of w did not change"
[ "$(stat -c %Z nodes/w.pbtxt)" -gt "$before" ] || fail "the ctime of w did not change"
[ "$(stat -c %Y .empiric/graph.pb)" -gt "$before" ] || fail "the mtime of graph.pb did not change"
expect "$(stat -c %Y nodes/y.pbtxt)" "$before" "the mtime of y"
changed=$(stat -c %Y nodes/w.pbtxt)
sleep 1.1
expect_ok sed -i 's/name: "x"/name: "x" device: "\/cpu:0"/' "$GRAPH"
[ "$(stat -c %Y nodes/x.pbtxt)" -gt "$changed" ] || fail "the mtime of x, changed in the file, did not change"
expect "$(stat -c %Y nodes/w.pbtxt)" "$changed" "the mtime of w after a change of the file"
expect "$(stat -c %Y nodes/y.pbtxt)" "$before" "the mtime of y after a change of the file"
grep -q 'time' "$GRAPH" && fail "the graph file has times"
cd /
