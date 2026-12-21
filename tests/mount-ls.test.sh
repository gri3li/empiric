# empiric mount ls prints every mount of empiricd, a line each: its graph,
# which names it to empiric mount show, or with --field the values of fields,
# apart by a tab. A mount whose empiricd died is there too.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/two"
cp tests/data/square.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/two.log" "$WORK/two.pbtxt" "$WORK/two" \
    --listen "127.0.0.1:$((PORT + 2))"
two=$(pgrep -f "empiricd $WORK/two.pbtxt")
"$EMPIRIC" mount ls >"$WORK/list"
grep -qx "$GRAPH" "$WORK/list" || fail "no $GRAPH in the list: $(cat "$WORK/list")"
grep -qx "$WORK/two.pbtxt" "$WORK/list" || fail "no $WORK/two.pbtxt in the list: $(cat "$WORK/list")"
"$EMPIRIC" mount ls --field graph,mount,state,pid >"$WORK/list"
grep -qx "$WORK/two.pbtxt	$WORK/two	up	$two" "$WORK/list" ||
    fail "no line of two with -o: $(cat "$WORK/list")"
expect_ok "$EMPIRIC" mount down "$WORK/two"
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
"$EMPIRIC" mount ls --field graph,state >"$WORK/list" 2>/dev/null
grep -qx "$GRAPH	dead" "$WORK/list" || fail "no dead mount in the list: $(cat "$WORK/list")"
grep -q "$WORK/two.pbtxt" "$WORK/list" && fail "two is down, still in the list: $(cat "$WORK/list")"
expect_ok "$EMPIRIC" mount down "$VFS"
