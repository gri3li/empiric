# A mount whose empiricd died shows in empiric mount show, dead, with no
# process nor listen, with a note of how to unmount it on stderr; empiric
# mount down unmounts it.
. "$(dirname "$0")/lib/lib.sh"
start
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
expect "$("$EMPIRIC" mount show "$VFS" 2>"$WORK/err")" "state   dead
pid     -
listen  -
graph   $GRAPH
mount   $VFS
logdir  $WORK/graph.events
log     -" "the status of a dead mount"
expect "$(cat "$WORK/err")" "empiric note: $VFS: empiricd is gone
hint: empiric mount down $VFS unmounts it" \
    "the note of a dead mount"
expect "$("$EMPIRIC" mount down "$VFS")" "unmounted $VFS" "what mount down says"
mountpoint -q "$VFS" && fail "still mounted"
true
