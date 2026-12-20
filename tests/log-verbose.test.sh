# Each -v shows one more level, the same for every scope: without it FATAL
# and ERROR, -v WARNING, -vv INFO (what is done, a line each), -vvv DEBUG
# (every request of FUSE). A message is "<time> [<pid>] <LEVEL> <SCOPE> <text>",
# in columns.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'op: "NoSuchOp"'
expect_log "ERROR   EMPIRICD   write /nodes/e.pbtxt: "
grep -q "^[0-9]\\{4\\}-[0-9]\\{2\\}-[0-9]\\{2\\} [0-9]\\{2\\}:[0-9]\\{2\\}:[0-9]\\{2\\}\\.[0-9]\\{3\\} \\[$PID\\] *ERROR   EMPIRICD   write" "$LOG" \
    || fail "no time before the message: $(cat "$LOG")"
grep -q ' \(WARNING\|INFO\|DEBUG\) ' "$LOG" && fail "more than errors without -v: $(cat "$LOG")"
stop || true
start tests/data/mul.pbtxt -v
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
grep -q ' \(INFO\|DEBUG\) ' "$LOG" && fail "INFO with -v: $(cat "$LOG")"
stop || true
start tests/data/mul.pbtxt -vv
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
expect_log "INFO    EMPIRICD   mounted at $VFS, server grpc://127.0.0.1:$PORT"
expect_log "INFO    EMPIRICD   write /nodes/z.pbtxt"
expect_log "INFO    TENSORFLOW Started server"
grep -q ' DEBUG ' "$LOG" && fail "DEBUG with -vv: $(cat "$LOG")"
stop || true
start tests/data/mul.pbtxt -vvv
cat "$VFS/nodes/y.pbtxt" >/dev/null
expect_log "DEBUG   FUSE       unique: " # a request of FUSE
grep -q 'All log messages before absl' "$LOG" && fail "absl writes to stderr itself: $(cat "$LOG")"
if grep -v -q '^[0-9]\{4\}-\|^ \{43\}' "$LOG"; then
    fail "a line not in the format: $(grep -v '^[0-9]\{4\}-\|^ \{43\}' "$LOG")"
fi
