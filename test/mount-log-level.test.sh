# The log of empiric mount up has what empiricd does, at --log-level info by
# default; --log-level error leaves only errors.
. "$(dirname "$0")/lib.sh"
cp example/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/info.log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at $VFS" "$WORK/info.log" || fail "the log at info: $(cat "$WORK/info.log")"
expect_ok "$EMPIRIC" mount down "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/error.log" --log-level error --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at" "$WORK/error.log" && fail "the log at error: $(cat "$WORK/error.log")"
expect_ok "$EMPIRIC" mount down "$VFS"
expect_error "log-level" "$EMPIRIC" mount up --log-level loud "$WORK/graph.pbtxt" "$VFS"
