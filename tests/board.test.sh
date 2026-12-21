# empiric board starts TensorBoard on the logdir of a graph, named by the
# target or the source of its mount, tells it by board show, as mount show
# does, with the mount of its graph, lists it, starts it once, and stops it,
# by the graph after the unmount too; its run graph is the graph of the
# mount, and the title of its page the file of the graph.
. "$(dirname "$0")/lib/lib.sh"
start
board=$((PORT + 3))
trap '"$EMPIRIC" board down "$GRAPH" >/dev/null 2>&1 || true; cleanup' EXIT
up=$("$EMPIRIC" board up --listen ":$board" "$VFS")
pid=$("$EMPIRIC" board show --field pid "$GRAPH")
expect "$up" "state   up
pid     $pid
listen  http://127.0.0.1:$board
graph   $GRAPH
mount   $VFS
logdir  $WORK/graph.events
log     $WORK/graph.logs/tensorboard.log
samples -
purge   true
reload  5
title   graph.pbtxt" "what board up says"
expect "$("$EMPIRIC" board show "$VFS")" "$up" "the status by the target"
expect "$("$EMPIRIC" board show "$GRAPH")" "$up" "the status by the source"
"$EMPIRIC" board ls >"$WORK/list"
grep -qx "$GRAPH" "$WORK/list" || fail "no $GRAPH in board ls: $(cat "$WORK/list")"
"$EMPIRIC" board ls --field graph,mount,pid >"$WORK/list"
grep -qx "$GRAPH	$VFS	$pid" "$WORK/list" || fail "no line with -o in board ls: $(cat "$WORK/list")"
expect_error "graph is required" "$EMPIRIC" board show
expect "$("$EMPIRIC" board show --field listen,logdir "$GRAPH")" \
    "http://127.0.0.1:$board	$WORK/graph.events" "fields, a tab apart"
expect "$(curl -s "http://localhost:$board/data/runs")" '["graph"]' "the runs of TensorBoard"
curl -s "http://localhost:$board/data/environment" | grep -q '"window_title": *"graph.pbtxt"' ||
    fail "not the file of the graph as the title: $(curl -s "http://localhost:$board/data/environment")"
[ -f "$WORK/graph.logs/tensorboard.log" ] || fail "no $WORK/graph.logs/tensorboard.log"
tr '\0' ' ' <"/proc/$pid/cmdline" | grep -q -- "--verbosity -1" || fail "not at warning: $(tr '\0' ' ' <"/proc/$pid/cmdline")"
expect_error "log-level" "$EMPIRIC" board up --log-level loud "$GRAPH"
expect "$("$EMPIRIC" board up "$GRAPH" 2>/dev/null)" "$up" "a second start"
expect "$("$EMPIRIC" board up --field pid "$GRAPH" 2>/dev/null)" "$pid" "a second start with --field"
cp tests/data/mul.pbtxt "$WORK/other.pbtxt"
expect_error "127.0.0.1:$board is in use by tensorboard" "$EMPIRIC" board up --listen ":$board" "$WORK/other.pbtxt"
expect_error "hint: --listen 127.0.0.1:$((board + 1)) is free" "$EMPIRIC" board up --listen ":$board" "$WORK/other.pbtxt"
expect_error "$WORK/nothing.pbtxt: no such graph" "$EMPIRIC" board up "$WORK/nothing.pbtxt"
mkdir "$WORK/dir"
expect_error "$WORK/dir: no mount of empiricd" "$EMPIRIC" board show "$WORK/dir"
stop
expect "$("$EMPIRIC" board show --field graph,mount "$GRAPH")" "$GRAPH	-" "the status after the unmount"
expect_ok "$EMPIRIC" board down "$GRAPH"
expect_error "$GRAPH: no board of tensorboard" "$EMPIRIC" board show "$GRAPH"
expect_error "$GRAPH: no board of tensorboard" "$EMPIRIC" board down "$GRAPH"
