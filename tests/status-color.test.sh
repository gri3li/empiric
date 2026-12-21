# With --color, a status has its labels as they are, its values bright blue,
# its state bold green when up, bold red when dead, - faint; the columns are
# as they are once the colors are cut. -o and ls print data: never painted.
# The note of a dead mount on stderr has no color, its hint cyan; mount down
# paints the path it unmounted, a value.
. "$(dirname "$0")/lib/lib.sh"
start
esc=$(printf '\033')
# p <code> <text>: <text> painted with the SGR <code>.
p() {
    printf '%s[%sm%s%s[0m' "$esc" "$1" "$2" "$esc"
}
expect "$("$EMPIRIC" mount show --color "$VFS")" "state   $(p '1;32' up)
pid     $(p 94 "$PID")
listen  $(p 94 "grpc://127.0.0.1:$PORT")
graph   $(p 94 "$GRAPH")
mount   $(p 94 "$VFS")
logdir  $(p 94 "$WORK/graph.events")
log     $(p 94 "$LOG")" "a status painted"
expect "$("$EMPIRIC" mount show --color "$VFS" | sed "s/$esc\[[0-9;]*m//g")" \
    "$("$EMPIRIC" mount show "$VFS")" "the same columns without the colors"
expect "$("$EMPIRIC" mount show --color --field state,pid "$VFS")" "up	$PID" "-o: no colors"
# ls lists the other mounts of the machine too.
ls=$("$EMPIRIC" mount ls --color)
echo "$ls" | grep -qx "$GRAPH" || fail "no $GRAPH in ls: $ls"
case $ls in *"$esc"*) fail "ls painted: $ls" ;; esac
kill -9 "$PID"
wait "$PID" 2>/dev/null || true
PID=
expect "$("$EMPIRIC" mount show --color "$VFS" 2>"$WORK/err" | head -2)" "state   $(p '1;31' dead)
pid     $(p 2 -)" "a dead state red, no pid faint"
expect "$(cat "$WORK/err")" "empiric note: $VFS: empiricd is gone
$esc[36mhint: empiric mount down $VFS unmounts it$esc[0m" \
    "the note of a dead mount, its hint cyan"
expect "$("$EMPIRIC" mount down --color "$VFS")" "unmounted $(p 94 "$VFS")" \
    "mount down: the path a value"
