# empiric node feeds leaves out what --input gives, as to empiric node run.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node feeds nodes/y.pbtxt --input x=3)" "" "the feeds of y, x given"
expect_error "--input nope: no node nope" "$EMPIRIC" node feeds nodes/y.pbtxt --input nope
