# A taken port exits 1, before anything is mounted.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/second"
code=0
"$EMPIRICD" "$GRAPH" "$WORK/second" --listen "127.0.0.1:$PORT" >"$WORK/second.log" 2>&1 || code=$?
expect "$code" "1" "the exit code"
! mountpoint -q "$WORK/second" || fail "the second is mounted"
