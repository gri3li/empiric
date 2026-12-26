# While the graph file is no graph, as with the marks of a conflict of git, the
# mount shows the graph before that, and refuses changes, which would write over
# it; and goes on once it is a graph again.
. "$(dirname "$0")/lib/lib.sh"
start
cp "$GRAPH" "$WORK/good"
{
    echo '<<<<<<< HEAD'
    cat "$WORK/good"
} >"$GRAPH"
cp "$GRAPH" "$WORK/bad"
expect "$(names "$VFS/nodes")" "w.pbtxt x.pbtxt y.pbtxt" "nodes/ of the graph before"
expect_error "Input/output error" put "$VFS/nodes/n.pbtxt" 'op: "NoOp"'
expect_log "$GRAPH:1:1: "
expect_log "another program has changed the file"
cmp -s "$GRAPH" "$WORK/bad" || fail "the file was written over"
expect "$(grep -c 'has changed the file' "$LOG")" "2" "the errors in the log, one of the read and one of the write"
sed 's/float_val: 2/float_val: 4/' "$WORK/good" >"$GRAPH"
expect_ok put "$VFS/nodes/n.pbtxt" 'op: "NoOp"'
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "12" "y of the mended file"
