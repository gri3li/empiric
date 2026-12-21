# Every empiricd of a graph appends to its log, <graph>.logs/empiricd.log,
# and the pid of each starts its lines; empiric mount show gives that pid
# and the log.
. "$(dirname "$0")/lib/lib.sh"
log=$WORK/graph.logs/empiricd.log
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
for time in one two; do
    expect_ok "$EMPIRIC" mount up --log-level info --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
    pid=$("$EMPIRIC" mount show --field pid "$VFS")
    expect "$("$EMPIRIC" mount show --field log "$VFS")" "$log" "the log of the $time start"
    grep -q "\[$pid\] *INFO    EMPIRICD   mounted at $VFS," "$log" ||
        fail "no line of the $time start with its pid $pid: $(cat "$log")"
    expect_ok "$EMPIRIC" mount down "$VFS"
done
[ "$(grep -c "mounted at $VFS," "$log")" = 2 ] || fail "not both starts in the log: $(cat "$log")"
