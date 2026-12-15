# By default empiricd prints only errors and warnings, and TensorFlow nothing
# below FATAL; -v adds what is done, as one line each; -vvv every request of
# FUSE.
. "$(dirname "$0")/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'op: "NoSuchOp"'
grep -q 'write /nodes/z.pbtxt$' "$LOG" && fail "a change is logged without -v: $(cat "$LOG")"
grep -q '^[IW][0-9]\{4\} ' "$LOG" && fail "TensorFlow logs without -v: $(cat "$LOG")"
expect_log "empiricd: write /nodes/e.pbtxt: "
stop || true
start example/mul.pbtxt -v
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
expect_log "empiricd: mounted at $VFS, server grpc://127.0.0.1:$PORT"
expect_log "empiricd: write /nodes/z.pbtxt"
stop || true
start example/mul.pbtxt -vvv
cat "$VFS/nodes/y.pbtxt" >/dev/null
expect_log "unique: " # a request of FUSE
