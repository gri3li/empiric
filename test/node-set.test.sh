# empiric node set changes an attribute and keeps the rest of the node.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node set nodes/w.pbtxt --attr value=5
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "15" "y for x=3, w=5"
expect "$(field nodes/w.pbtxt op)" "Const" "the op of w"
