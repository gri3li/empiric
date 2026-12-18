# empiric mount status lists every mount of empiricd, a block each: its
# target, then its state, pid, listen, graph, logdir and log; with a target or
# a source, only that one; -o prints only the values of fields, a line each,
# and a field it does not know is an error.
. "$(dirname "$0")/lib.sh"
start
mkdir -p "$WORK/two"
cp example/square.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/two.log" "$WORK/two.pbtxt" "$WORK/two" \
    --listen "127.0.0.1:$((PORT + 1000))"
two=$(pgrep -f "empiricd $WORK/two.pbtxt")
expect "$("$EMPIRIC" mount status "$WORK/two")" "$WORK/two
  state   up
  pid     $two
  listen  grpc://127.0.0.1:$((PORT + 1000))
  graph   $WORK/two.pbtxt
  logdir  $WORK/two.events
  log     $WORK/two.log" "the status of two"
all=$("$EMPIRIC" mount status)
case $all in
*"$VFS
  state   up
  pid     $PID
  listen  grpc://127.0.0.1:$PORT
  graph   $GRAPH
  logdir  $WORK/graph.events
  log     $LOG"*) ;;
*) fail "mount status has no $VFS: $all" ;;
esac
expect "$("$EMPIRIC" mount status "$WORK/two.pbtxt" | head -1)" "$WORK/two" "the status by the graph"
expect "$("$EMPIRIC" mount status -o pid "$WORK/two")" "$two" "a field"
expect "$("$EMPIRIC" mount status -o state,pid -o log "$WORK/two")" "up	$two	$WORK/two.log" \
    "fields, a tab apart"
expect "$("$EMPIRIC" mount status "$WORK/two" -o listen)" "grpc://127.0.0.1:$((PORT + 1000))" \
    "a field after the mount"
expect_error "--field: nope not in" "$EMPIRIC" mount status -o nope "$WORK/two"
expect_ok "$EMPIRIC" mount down "$WORK/two"
