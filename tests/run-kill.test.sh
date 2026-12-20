# A run killed with SIGKILL stops its step on the server: the dequeue that
# waited on an empty queue is cancelled, and takes nothing put in later. The
# log of the cancel is a warning of TensorFlow: -v.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/queue.pbtxt -v
timeout 60 "$EMPIRIC" node run "$VFS/nodes/d.pbtxt" >"$WORK/d.out" 2>&1 &
D=$!
sleep 1 # the step waits on the server
# timeout is the parent of the run: the signal goes to the run itself.
kill -0 "$(pgrep -P $D)" 2>/dev/null || fail "the run of d ended: $(cat "$WORK/d.out")"
kill -KILL "$(pgrep -P $D)"
wait $D || true
tries=0
until grep -q 'cancelled' "$LOG" || [ $tries -ge 100 ]; do
    tries=$((tries + 1))
    sleep 0.1
done
expect_log "cancelled"
expect_ok "$EMPIRIC" node run "$VFS/nodes/e.pbtxt"
sleep 0.5
expect "$("$EMPIRIC" node run "$VFS/nodes/s.pbtxt" 2>/dev/null)" "1" "the size of q"
