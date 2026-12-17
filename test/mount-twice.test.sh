# A graph is mounted once: a second empiricd on it would save its own copy
# over the edits of the first. empiric mount start refuses it, and empiricd
# itself, by a lock on the logdir of the graph.
. "$(dirname "$0")/lib.sh"
start
mkdir "$WORK/b"
expect_error "$GRAPH is mounted at $VFS already: two empiricd would overwrite each other's saves" \
    "$EMPIRIC" mount start "$GRAPH" "$WORK/b" --listen "127.0.0.1:$((PORT + 1000))"
expect_error "hint: use $VFS, stop it with empiric mount stop $VFS, or mount a copy of the graph" \
    "$EMPIRIC" mount start "$GRAPH" "$WORK/b" --listen "127.0.0.1:$((PORT + 1000))"
expect_error "$GRAPH is mounted at $VFS already" \
    "$EMPIRICD" "$GRAPH" "$WORK/b" --listen "127.0.0.1:$((PORT + 1000))"
mountpoint -q "$WORK/b" && fail "$WORK/b is mounted"
cp "$GRAPH" "$WORK/copy.pbtxt"
expect_ok "$EMPIRIC" mount start --log-file "$WORK/b.log" "$WORK/copy.pbtxt" "$WORK/b" \
    --listen "127.0.0.1:$((PORT + 1000))"
expect "$(cat "$WORK/b/.empiric/logdir")" "$WORK/copy.events" "the logdir of the copy"
expect_ok "$EMPIRIC" mount stop "$WORK/copy.pbtxt"
