# A mount whose empiricd died shows in empiric mount status with no process,
# and empiric mount stop unmounts it.
. "$(dirname "$0")/lib.sh"
start
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
case $("$EMPIRIC" mount status "$VFS") in
*"pid     none: empiricd is gone"*) ;;
*) fail "mount status: $("$EMPIRIC" mount status "$VFS")" ;;
esac
expect "$("$EMPIRIC" mount stop "$VFS")" "unmounted $VFS" "what mount stop says"
mountpoint -q "$VFS" && fail "still mounted"
true
