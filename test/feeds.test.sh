# empiric node feeds prints the placeholders a node needs: name, type, shape.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node feeds nodes/y.pbtxt)" "x float ?" "the feeds of y"
expect "$("$EMPIRIC" node feeds nodes/w.pbtxt)" "" "the feeds of w"
