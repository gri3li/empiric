# Every empiricd of a graph appends to its log, <graph>.logs/empiricd.log,
# and the pid of each starts its lines; empiric mount status gives that pid
# and the log.
. "$(dirname "$0")/lib.sh"
log=$WORK/graph.logs/empiricd.log
cp example/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
for time in one two; do
    expect_ok "$EMPIRIC" mount up --log-level info --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
    status=$("$EMPIRIC" mount status "$VFS")
    pid=$(printf '%s\n' "$status" | sed -n 's/^  pid     //p')
    case $status in
    *"  log     $log"*) ;;
    *) fail "the log of the $time start: $status" ;;
    esac
    grep -q "\[$pid\] *INFO    EMPIRICD   mounted at $VFS," "$log" ||
        fail "no line of the $time start with its pid $pid: $(cat "$log")"
    expect_ok "$EMPIRIC" mount down "$VFS"
done
[ "$(grep -c "mounted at $VFS," "$log")" = 2 ] || fail "not both starts in the log: $(cat "$log")"
