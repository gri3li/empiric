# An empiricd whose file is gone, as after a rebuild of empiricd while it
# runs, is the process of its mount still: /proc/<pid>/exe shows it as
# "empiricd (deleted)". empiric mount show tells it up, with its pid, and
# empiric mount down stops it, not only unmounts it.
. "$(dirname "$0")/lib/lib.sh"
mkdir "$WORK/bin"
cp "$EMPIRICD" "$WORK/bin/empiricd"
EMPIRICD=$WORK/bin/empiricd
start
rm "$WORK/bin/empiricd"
case $(readlink "/proc/$PID/exe") in
*" (deleted)") ;;
*) fail "the file of empiricd is not gone: $(readlink "/proc/$PID/exe")" ;;
esac
expect "$("$EMPIRIC" mount show --field state,pid "$VFS")" "up	$PID" "the status of a rebuilt empiricd"
expect "$("$EMPIRIC" mount down "$VFS")" "empiricd $PID stopped" "what mount down says"
wait "$PID" 2>/dev/null || true
kill -0 "$PID" 2>/dev/null && fail "empiricd $PID still runs"
PID=
true
