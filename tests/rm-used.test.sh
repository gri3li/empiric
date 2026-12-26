# rm of an input of another node removes it: the other keeps the input, which is
# saved, and takes the node again once there is one.
. "$(dirname "$0")/lib/lib.sh"
start
cp "$VFS/nodes/w.pbtxt" "$WORK/w"
expect_ok rm "$VFS/nodes/w.pbtxt"
expect "$(field "$VFS/nodes/y.pbtxt" input)" "x w" "the inputs of y"
grep -q 'input: "w"' "$GRAPH" || fail "the saved y has no input w"
expect_error "nodes/y.pbtxt: no node w" "$EMPIRIC" check "$VFS"
expect_ok cp "$WORK/w" "$VFS/nodes/w.pbtxt"
expect_ok "$EMPIRIC" check "$VFS"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "6" "y with w again"
