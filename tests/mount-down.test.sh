# empiric mount down ends empiricd and returns after its end: the mount is
# gone, and the port free for the next start.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT"
pid=$(pgrep -f "empiricd $WORK/graph.pbtxt")
out=$("$EMPIRIC" mount down "$VFS") || fail "mount down: $out"
expect "$out" "empiricd $pid stopped" "what mount down says"
mountpoint -q "$VFS" && fail "still mounted"
kill -0 "$pid" 2>/dev/null && fail "empiricd $pid still runs"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT"
expect_ok "$EMPIRIC" mount down "$VFS"
