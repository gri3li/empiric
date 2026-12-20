# The log of empiric mount up has what goes wrong, at --log-level warning by
# default; --log-level info has what empiricd does too.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/warning.log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at" "$WORK/warning.log" && fail "the log at warning: $(cat "$WORK/warning.log")"
expect_ok "$EMPIRIC" mount down "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/info.log" --log-level info --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$VFS"
grep -q "mounted at $VFS" "$WORK/info.log" || fail "the log at info: $(cat "$WORK/info.log")"
expect_ok "$EMPIRIC" mount down "$VFS"
expect_error "log-level" "$EMPIRIC" mount up --log-level loud "$WORK/graph.pbtxt" "$VFS"
