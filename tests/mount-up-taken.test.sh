# empiric mount up is up once: the same graph at the same directory, mounted
# already, is left as it is, exit code 0, and printed as by a start, --field too;
# another graph there is an error.
. "$(dirname "$0")/lib/lib.sh"
start
out=$("$EMPIRIC" mount up --log-file "$WORK/log" "$GRAPH" "$VFS" 2>"$WORK/err") || fail "a second up: $out"
expect "$out" "$("$EMPIRIC" mount show "$VFS")" "a second up"
expect "$("$EMPIRIC" mount up --field pid,listen "$GRAPH" "$VFS" 2>/dev/null)" \
    "$PID	grpc://127.0.0.1:$PORT" "a second up with --field"
expect "$(cat "$WORK/err")" "empiric note: empiricd mounts $GRAPH at $VFS already" \
    "the note of a second up"
cp tests/data/square.pbtxt "$WORK/other.pbtxt"
expect_error "$VFS: empiricd mounts $GRAPH there already" \
    "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/other.pbtxt" "$VFS"
