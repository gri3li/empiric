# empiric node ch keeps the comment of the node.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
put nodes/q.pbtxt '# hello
node { name: "q" op: "NoOp" }'
expect_ok "$EMPIRIC" node ch nodes/q.pbtxt --device /cpu:0
grep -q '^# hello$' nodes/q.pbtxt || fail "the comment of q: $(cat nodes/q.pbtxt)"
