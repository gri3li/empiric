# A mount whose empiricd died shows in empiric mount status with no process,
# and empiric mount down unmounts it.
. "$(dirname "$0")/lib.sh"
start
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
case $("$EMPIRIC" mount status "$VFS") in
*"pid     none: empiricd is gone"*) ;;
*) fail "mount status: $("$EMPIRIC" mount status "$VFS")" ;;
esac
expect "$("$EMPIRIC" mount down "$VFS")" "unmounted $VFS" "what mount down says"
mountpoint -q "$VFS" && fail "still mounted"
true
