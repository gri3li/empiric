# A run killed with SIGKILL stops its step on the server: the dequeue that
# waited on an empty queue is cancelled, and takes nothing put in later. The
# log of the cancel is a warning of TensorFlow: -v.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/queue.pbtxt -v
timeout 60 "$EMPIRIC" node run "$VFS/nodes/w.pbtxt" >"$WORK/w.out" 2>&1 &
W=$!
# The step is on the server and waits for q: it has marked that it started.
tries=0
until [ "$("$EMPIRIC" node run "$VFS/nodes/marks.pbtxt" 2>/dev/null)" = 1 ]; do
    kill -0 "$W" 2>/dev/null || fail "the run of w ended: $(cat "$WORK/w.out")"
    tries=$((tries + 1))
    [ $tries -lt 100 ] || fail "the step of w did not start"
    sleep 0.1
done
# timeout is the parent of the run: the signal goes to the run itself.
kill -KILL "$(pgrep -P $W)"
wait $W || true
tries=0
until grep -q 'cancelled' "$LOG" || [ $tries -ge 100 ]; do
    tries=$((tries + 1))
    sleep 0.1
done
expect_log "cancelled"
expect_ok "$EMPIRIC" node run "$VFS/nodes/e.pbtxt"
sleep 0.5
expect "$("$EMPIRIC" node run "$VFS/nodes/s.pbtxt" 2>/dev/null)" "1" "the size of q"
