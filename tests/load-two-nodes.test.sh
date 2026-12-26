# A graph file with two nodes of one name, which are one file, is not mounted.
. "$(dirname "$0")/lib/lib.sh"
printf '%s\n' 'node { name: "x" op: "NoOp" }' 'node { name: "x" op: "NoOp" }' >"$WORK/graph.pbtxt"
mkdir -p "$VFS"
if timeout 20 "$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1; then
    fail "a graph with two nodes x mounted"
fi
expect_log "$WORK/graph.pbtxt: two nodes x"
