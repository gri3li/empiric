# A graph file with a node of tmp/, the scope of the temporary nodes, is not
# mounted: its nodes would be dropped at the next save.
. "$(dirname "$0")/lib/lib.sh"
cat >"$WORK/graph.pbtxt" <<'GRAPH'
node { name: "tmp/x" op: "NoOp" }
GRAPH
mkdir -p "$VFS"
if "$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1; then
    fail "a graph with tmp/x mounted"
fi
grep -q "a node tmp/x of the scope tmp, which is of the temporary nodes, never saved; rename the scope" "$LOG" ||
    fail "no reason: $(cat "$LOG")"
