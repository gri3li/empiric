# empiric node ch makes a change that does not fit, of an input or of what takes
# the node, and says so in a note.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr value=1
expect_note "y: inputs disagree on T: x is float, c is int32" "$EMPIRIC" node ch nodes/y.pbtxt --input 1=c
expect "$(field nodes/y.pbtxt input)" "x c" "the inputs of y"
expect_ok "$EMPIRIC" node ch nodes/y.pbtxt --input 1=w
expect_note "nodes/y.pbtxt: takes x as float, it is double" "$EMPIRIC" node ch nodes/x.pbtxt --attr dtype=double
grep -q DT_DOUBLE nodes/x.pbtxt || fail "x is not changed"
