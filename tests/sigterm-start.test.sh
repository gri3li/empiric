# SIGTERM while empiricd starts, before its loop takes signals, waits for the
# loop: empiricd still unmounts and exits 0, and leaves no mount behind. The
# signal comes once main() runs, when its thread blocks SIGTERM (SigBlk of
# /proc, bit 15), or once it is mounted. The process is the shell first, which
# blocks every signal for a moment as it forks: only empiricd counts, by its name.
. "$(dirname "$0")/lib/lib.sh"
mkdir -p "$VFS"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
"$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1 &
PID=$!
blocked() {
    mask=$(awk '/^Name:/ { name = $2 } /^SigBlk:/ && name == "empiricd" { print $2 }' "/proc/$PID/status" 2>/dev/null)
    [ -n "$mask" ] && [ $((0x$mask & 0x4000)) -ne 0 ]
}
until blocked || mountpoint -q "$VFS"; do
    kill -0 "$PID" 2>/dev/null || fail "empiricd did not start"
done
code=0
stop || code=$?
expect "$code" "0" "the exit code of a SIGTERM at the start"
! mountpoint -q "$VFS" || fail "still mounted"
