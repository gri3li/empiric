# An editor that moves a file aside, writes a new one and removes the old one:
# the node is a draft meanwhile, what takes it keeps the input, and takes the
# new node. A move back gives the node back.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok mv "$VFS/nodes/w.pbtxt" "$VFS/nodes/w.pbtxt~"
expect "$(names "$VFS/nodes")" "w.pbtxt~ x.pbtxt y.pbtxt" "nodes/ with w aside"
expect "$(field "$VFS/nodes/w.pbtxt~" op)" "Const" "the text of the draft"
expect "$(field "$VFS/nodes/y.pbtxt" input)" "x w" "the inputs of y"
grep -q 'name: "w"' "$GRAPH" && fail "w is in the saved graph"
expect_ok sh -c "sed 's/float_val: 2/float_val: 5/' '$VFS/nodes/w.pbtxt~' >'$VFS/nodes/w.pbtxt'"
expect_ok rm "$VFS/nodes/w.pbtxt~"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "15" "y with the new w"
expect_ok mv "$VFS/nodes/w.pbtxt" "$VFS/nodes/aside"
expect_ok mv "$VFS/nodes/aside" "$VFS/nodes/w.pbtxt"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "15" "y with w moved back"
expect_ok mkdir "$VFS/nodes/s"
expect_error "Is a directory" python3 -c "import os; os.rename('$VFS/nodes/w.pbtxt', '$VFS/nodes/s')"
[ -e "$VFS/nodes/w.pbtxt" ] || fail "w is gone"
