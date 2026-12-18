# A mount whose empiricd died shows in empiric mount status, dead, with no
# process nor listen, with a note of how to unmount it on stderr; empiric
# mount down unmounts it.
. "$(dirname "$0")/lib.sh"
start
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
expect "$("$EMPIRIC" mount status "$VFS" 2>"$WORK/err")" "$VFS
  state   dead
  pid     -
  listen  -
  graph   $GRAPH
  logdir  $WORK/graph.events
  log     -" "the status of a dead mount"
expect "$(cat "$WORK/err")" "$VFS: empiricd is gone; empiric mount down $VFS unmounts it" \
    "the note of a dead mount"
expect "$("$EMPIRIC" mount down "$VFS")" "unmounted $VFS" "what mount down says"
mountpoint -q "$VFS" && fail "still mounted"
true
