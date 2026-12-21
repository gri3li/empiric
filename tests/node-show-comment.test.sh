# empiric node show prints the comment of a node as its last field, a line of
# the comment a line of the block; --field comment gives its first line, for a
# table. A node with none shows -.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
put nodes/q.pbtxt '# q is y, for a run.
#
#   Indented stays.
op: "Identity" input: "y"'
expect "$("$EMPIRIC" node show nodes/q.pbtxt | sed -n '/^comment/,/^inputs/p')" "comment q is y, for a run.

          Indented stays.

inputs" "the comment of q"
expect "$("$EMPIRIC" node show nodes/y.pbtxt | grep '^comment')" "comment -" "y with no comment"
expect "$("$EMPIRIC" node show --field name,comment nodes/q.pbtxt nodes/y.pbtxt)" \
    "$(printf 'q\tq is y, for a run.\ny\t-')" "-o comment, a line per node"
