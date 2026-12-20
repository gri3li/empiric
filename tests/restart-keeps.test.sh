# A change is there after a restart on the saved graph.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
stop
"$EMPIRICD" "$GRAPH" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1 &
PID=$!
while ! mountpoint -q "$VFS"; do sleep 0.05; done
expect "$(field "$VFS/nodes/z.pbtxt" op)" "Identity" "the op of z"
