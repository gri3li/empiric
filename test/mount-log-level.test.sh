# The log of empiric mount start has what empiricd does, at --log-level info by
# default; -e error leaves only errors.
. "$(dirname "$0")/lib.sh"
cp example/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
expect_ok "$EMPIRIC" mount start -f "$WORK/info.log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at $VFS" "$WORK/info.log" || fail "the log at info: $(cat "$WORK/info.log")"
expect_ok "$EMPIRIC" mount stop "$VFS"
expect_ok "$EMPIRIC" mount start -f "$WORK/error.log" -e error --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at" "$WORK/error.log" && fail "the log at error: $(cat "$WORK/error.log")"
expect_ok "$EMPIRIC" mount stop "$VFS"
expect_error "log-level" "$EMPIRIC" mount start -e loud "$WORK/graph.pbtxt" "$VFS"
