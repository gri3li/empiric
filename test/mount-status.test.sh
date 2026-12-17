# empiric mount status lists every mount of empiricd, with its graph, server,
# logdir, process and log; with a directory, only that one.
. "$(dirname "$0")/lib.sh"
start
mkdir -p "$WORK/two"
cp example/square.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount start --log-file "$WORK/two.log" "$WORK/two.pbtxt" "$WORK/two" \
    --listen "127.0.0.1:$((PORT + 1000))" --logdir "$WORK/runs/"
two=$(pgrep -f "empiricd $WORK/two.pbtxt")
expect "$("$EMPIRIC" mount status "$WORK/two")" "$WORK/two
  graph   $WORK/two.pbtxt
  server  grpc://127.0.0.1:$((PORT + 1000))
  logdir  $WORK/runs
  pid     $two
  log     $WORK/two.log" "the status of two"
all=$("$EMPIRIC" mount status)
case $all in
*"$VFS
  graph   $GRAPH
  server  grpc://127.0.0.1:$PORT
  logdir  $WORK/logs
  pid     $PID
  log     $LOG"*) ;;
*) fail "mount status has no $VFS: $all" ;;
esac
expect_ok "$EMPIRIC" mount stop "$WORK/two"
