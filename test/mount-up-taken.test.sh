# empiric mount up is up once: the same graph at the same directory, mounted
# already, is left as it is, exit code 0; another graph there is an error.
. "$(dirname "$0")/lib.sh"
start
out=$("$EMPIRIC" mount up --log-file "$WORK/log" "$GRAPH" "$VFS" 2>"$WORK/err") || fail "a second up: $out"
expect "$out" "empiricd $PID: $GRAPH at $VFS, grpc://127.0.0.1:$PORT, log $LOG" "a second up"
expect "$(cat "$WORK/err")" "empiricd mounts $GRAPH at $VFS already" "the note of a second up"
cp example/square.pbtxt "$WORK/other.pbtxt"
expect_error "$VFS: empiricd mounts $GRAPH there already" \
    "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/other.pbtxt" "$VFS"
