# empiric mount status prints the mount of a target or a source, a field a
# line: its state, pid, listen, graph, mount, logdir and log; -o prints only
# the values of fields, apart by a tab, and a field it does not know is an
# error. The mount is required: all the mounts are of empiric mount list.
. "$(dirname "$0")/lib.sh"
start
mkdir -p "$WORK/two"
cp example/square.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/two.log" "$WORK/two.pbtxt" "$WORK/two" \
    --listen "127.0.0.1:$((PORT + 1000))"
two=$(pgrep -f "empiricd $WORK/two.pbtxt")
expect "$("$EMPIRIC" mount status "$WORK/two")" "state   up
pid     $two
listen  grpc://127.0.0.1:$((PORT + 1000))
graph   $WORK/two.pbtxt
mount   $WORK/two
logdir  $WORK/two.events
log     $WORK/two.log" "the status of two"
expect "$("$EMPIRIC" mount status "$VFS")" "state   up
pid     $PID
listen  grpc://127.0.0.1:$PORT
graph   $GRAPH
mount   $VFS
logdir  $WORK/graph.events
log     $LOG" "the status of the first"
expect "$("$EMPIRIC" mount status "$WORK/two.pbtxt")" "$("$EMPIRIC" mount status "$WORK/two")" \
    "the status by the graph"
expect "$("$EMPIRIC" mount status -o pid "$WORK/two")" "$two" "a field"
expect "$("$EMPIRIC" mount status -o state,pid -o log "$WORK/two")" "up	$two	$WORK/two.log" \
    "fields, a tab apart"
expect "$("$EMPIRIC" mount status "$WORK/two" -o listen)" "grpc://127.0.0.1:$((PORT + 1000))" \
    "a field after the mount"
expect_error "--field: nope not in" "$EMPIRIC" mount status -o nope "$WORK/two"
expect_error "graph is required" "$EMPIRIC" mount status
mkdir "$WORK/dir"
expect_error "$WORK/dir: no mount of empiricd" "$EMPIRIC" mount status "$WORK/dir"
expect_ok "$EMPIRIC" mount down "$WORK/two"
