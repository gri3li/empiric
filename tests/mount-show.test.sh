# empiric mount show prints the mount of a target or a source, a field a
# line: its state, pid, listen, graph, mount, logdir and log; -o prints only
# the values of fields, apart by a tab, and a field it does not know is an
# error. The mount is required: all the mounts are of empiric mount ls.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/two"
cp tests/data/square.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/two.log" "$WORK/two.pbtxt" "$WORK/two" \
    --listen "127.0.0.1:$((PORT + 2))"
two=$(pgrep -f "empiricd $WORK/two.pbtxt")
expect "$("$EMPIRIC" mount show "$WORK/two")" "state   up
pid     $two
listen  grpc://127.0.0.1:$((PORT + 2))
graph   $WORK/two.pbtxt
mount   $WORK/two
logdir  $WORK/two.events
log     $WORK/two.log" "the status of two"
expect "$("$EMPIRIC" mount show "$VFS")" "state   up
pid     $PID
listen  grpc://127.0.0.1:$PORT
graph   $GRAPH
mount   $VFS
logdir  $WORK/graph.events
log     $LOG" "the status of the first"
expect "$("$EMPIRIC" mount show "$WORK/two.pbtxt")" "$("$EMPIRIC" mount show "$WORK/two")" \
    "the status by the graph"
expect "$("$EMPIRIC" mount show --field pid "$WORK/two")" "$two" "a field"
expect "$("$EMPIRIC" mount show --field state,pid --field log "$WORK/two")" "up	$two	$WORK/two.log" \
    "fields, a tab apart"
expect "$("$EMPIRIC" mount show "$WORK/two" --field listen)" "grpc://127.0.0.1:$((PORT + 2))" \
    "a field after the mount"
expect_error "--field: nope not in" "$EMPIRIC" mount show --field nope "$WORK/two"
expect_error "graph is required" "$EMPIRIC" mount show
mkdir "$WORK/dir"
expect_error "$WORK/dir: no mount of empiricd" "$EMPIRIC" mount show "$WORK/dir"
expect_ok "$EMPIRIC" mount down "$WORK/two"
