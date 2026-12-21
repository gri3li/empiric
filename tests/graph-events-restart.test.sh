# The graph goes to the run graph of the logdir at the next step after a
# restart of empiricd too, so that TensorBoard keeps every version, its steps
# never going back.
. "$(dirname "$0")/lib/lib.sh"
start
put "$VFS/nodes/q.pbtxt" 'op: "NoOp"' || fail "write q"
stop
"$EMPIRICD" "$GRAPH" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1 &
PID=$!
while ! mountpoint -q "$VFS"; do sleep 0.05; done
put "$VFS/nodes/r.pbtxt" 'op: "NoOp"' || fail "write r"
expect "$("$EMPIRIC" board inspect --run graph --field points,steps,from,to,disorder "$VFS")" \
    "$(printf '4\t4\t0\t3\t0')" "the graph at the load, q, the load again, r"
