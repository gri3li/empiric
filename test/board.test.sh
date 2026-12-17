# empiric board starts TensorBoard on the logdir of a mount, tells it by
# status, starts it once, and stops it; its run graph is the graph of the
# mount.
. "$(dirname "$0")/lib.sh"
start
board=$((PORT + 3000))
trap '"$EMPIRIC" board stop "$board" >/dev/null 2>&1 || true; cleanup' EXIT
expect "$("$EMPIRIC" board start --listen ":$board" "$VFS")" "http://localhost:$board" "the address"
expect "$("$EMPIRIC" board status "$VFS" | cut -f1,2)" "http://localhost:$board	$WORK/logs" \
    "the status by the mount"
expect "$("$EMPIRIC" board status "$WORK/logs/" | cut -f1)" "http://localhost:$board" \
    "the status by the logdir"
expect "$(curl -s "http://localhost:$board/data/runs")" '["graph"]' "the runs of TensorBoard"
expect "$("$EMPIRIC" board start "$VFS" 2>/dev/null)" "http://localhost:$board" "a second start"
mkdir "$WORK/other"
expect_error "127.0.0.1:$board is in use by tensorboard" "$EMPIRIC" board start --listen ":$board" "$WORK/other"
expect_error "hint: --listen 127.0.0.1:$((board + 1)) is free" "$EMPIRIC" board start --listen ":$board" "$WORK/other"
expect_ok "$EMPIRIC" board stop "$board"
expect_error "$WORK/logs: no board shows it" "$EMPIRIC" board status "$VFS"
expect_error "no board at the port $board" "$EMPIRIC" board stop "$board"
