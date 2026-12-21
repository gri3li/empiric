# empiric node mk --comment makes the node with its comment, an --comment a line of it: the
# lines of # at the top of its file, after the shebang, as node show tells.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/q.pbtxt Identity --input y --comment 'q is y, for a run.' --comment '' --comment '  Indented stays.'
expect "$(sed -n 3,5p nodes/q.pbtxt)" "$(printf '%s\n' '# q is y, for a run.' '#' '#   Indented stays.')" \
    "the comment in the file of q"
expect "$(sed -n 6p nodes/q.pbtxt)" "node {" "the node after its comment"
expect "$("$EMPIRIC" node show --field comment nodes/q.pbtxt)" "q is y, for a run." "the comment of q in show"
expect "$("$EMPIRIC" node mk --dry-run nodes/r.pbtxt NoOp --comment 'r waits.' | sed -n 3p)" "# r waits." \
    "--dry-run prints the comment"
expect "$("$EMPIRIC" node run nodes/q.pbtxt --input x=3)" "6" "q for x=3"
