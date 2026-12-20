# With --color, node run paints nothing: the names of its outputs are
# labels, and the values data. mount down paints the pid it stopped, a value.
. "$(dirname "$0")/lib/lib.sh"
start
esc=$(printf '\033')
expect "$("$EMPIRIC" node run --color "$VFS/nodes/y.pbtxt" --input x=3 --output w 2>/dev/null)" \
    "y:0 = 6
w:0 = 2" "the names and the values as they are"
expect "$("$EMPIRIC" node run --color "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" \
    "one output: its value only"
expect "$("$EMPIRIC" mount down --color "$VFS")" "empiricd $esc[94m$PID$esc[0m stopped" \
    "mount down: the pid a value"
wait "$PID" 2>/dev/null || true
PID=
true
