# mv of a draft onto a node writes the node; a refused one leaves both, and a
# node is not renamed to a draft.
. "$(dirname "$0")/lib/lib.sh"
start
put "$VFS/nodes/new" 'op: "Add" input: "x" input: "w"'
mv "$VFS/nodes/new" "$VFS/nodes/y.pbtxt"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Add" "the op of y"
[ ! -e "$VFS/nodes/new" ] || fail "the draft is there after mv"
put "$VFS/nodes/bad" 'op: "NoSuchOp"'
expect_error "Operation not permitted" mv "$VFS/nodes/bad" "$VFS/nodes/y.pbtxt"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Add" "the op of y after a refusal"
[ -e "$VFS/nodes/bad" ] || fail "the refused draft is gone"
expect_error "Operation not permitted" mv "$VFS/nodes/y.pbtxt" "$VFS/nodes/y.pbtxt~"
[ -e "$VFS/nodes/y.pbtxt" ] || fail "y is gone"
