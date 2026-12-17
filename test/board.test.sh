# empiric board starts TensorBoard on the logdir of a graph, named by the
# target or the source of its mount, tells it by status, starts it once, and
# stops it, by the graph after the unmount too; its run graph is the graph of
# the mount.
. "$(dirname "$0")/lib.sh"
start
board=$((PORT + 3000))
trap '"$EMPIRIC" board down "$GRAPH" >/dev/null 2>&1 || true; cleanup' EXIT
expect "$("$EMPIRIC" board up --listen ":$board" "$VFS")" "http://localhost:$board" "the address"
expect "$("$EMPIRIC" board status "$VFS" | cut -f1,2)" "http://localhost:$board	$WORK/graph.events" \
    "the status by the target"
expect "$("$EMPIRIC" board status "$GRAPH" | cut -f1)" "http://localhost:$board" \
    "the status by the source"
expect "$(curl -s "http://localhost:$board/data/runs")" '["graph"]' "the runs of TensorBoard"
[ -f "$WORK/graph.logs/tensorboard.log" ] || fail "no $WORK/graph.logs/tensorboard.log"
pid=$("$EMPIRIC" board status "$GRAPH" | cut -f3)
tr '\0' ' ' <"/proc/$pid/cmdline" | grep -q -- "--verbosity -1" || fail "not at warning: $(tr '\0' ' ' <"/proc/$pid/cmdline")"
expect_error "log-level" "$EMPIRIC" board up --log-level loud "$GRAPH"
expect "$("$EMPIRIC" board up "$GRAPH" 2>/dev/null)" "http://localhost:$board" "a second start"
cp example/mul.pbtxt "$WORK/other.pbtxt"
expect_error "127.0.0.1:$board is in use by tensorboard" "$EMPIRIC" board up --listen ":$board" "$WORK/other.pbtxt"
expect_error "hint: --listen 127.0.0.1:$((board + 1)) is free" "$EMPIRIC" board up --listen ":$board" "$WORK/other.pbtxt"
expect_error "$WORK/nothing.pbtxt: no such graph" "$EMPIRIC" board up "$WORK/nothing.pbtxt"
mkdir "$WORK/dir"
expect_error "$WORK/dir: no mount of empiricd" "$EMPIRIC" board status "$WORK/dir"
stop
expect_ok "$EMPIRIC" board down "$GRAPH"
expect_error "$WORK/graph.events: no board shows it" "$EMPIRIC" board status "$GRAPH"
expect_error "$WORK/graph.events: no board shows it" "$EMPIRIC" board down "$GRAPH"
