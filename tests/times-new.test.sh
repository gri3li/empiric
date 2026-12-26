# A new node has its times of now, not of the graph.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
loaded=$(stat -c %Y .empiric/graph.pb)
sleep 1.1
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt Identity --input y
[ "$(stat -c %Y nodes/z.pbtxt)" -gt "$loaded" ] || fail "the mtime of z is not now"
grep -A3 'name: "z"' "$GRAPH" >/dev/null && grep -q '_btime' "$GRAPH" || fail "z has no _btime"
true
