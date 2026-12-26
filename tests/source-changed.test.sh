# A change of the graph file by another program is in the mount at once, whether
# it writes the file or puts another in its place, and the next change of the
# mount keeps it.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/mul.pbtxt -vv
# In place of the file, as git and sed -i do.
expect_ok sed -i 's/float_val: 2/float_val: 5/' "$GRAPH"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "15" "y with the w of the file"
expect_log "read $GRAPH anew"
# Into the file.
echo 'node { name: "n" op: "Neg" input: "y" attr { key: "T" value { type: DT_FLOAT } } }' >>"$GRAPH"
expect "$(names "$VFS/nodes")" "n.pbtxt w.pbtxt x.pbtxt y.pbtxt" "nodes/ with the n of the file"
expect_ok sed -i 's/float_val: 5/float_val: 7/' "$GRAPH"
expect_ok put "$VFS/nodes/m.pbtxt" 'op: "Neg" input: "n"'
grep -q 'float_val: 7' "$GRAPH" || fail "the change of the file is lost: $(cat "$GRAPH")"
grep -q 'name: "m"' "$GRAPH" || fail "the change of the mount is lost"
expect "$("$EMPIRIC" node run "$VFS/nodes/m.pbtxt" --input x=2)" "14" "m"
# What a node was: only one that changed has a new time.
touch -d '2020-01-01' "$VFS/nodes/x.pbtxt" "$VFS/nodes/w.pbtxt"
expect_ok sed -i 's/float_val: 7/float_val: 8/' "$GRAPH"
expect "$(find "$VFS/nodes" -newermt '2021-01-01' -name '[xw].pbtxt')" "$VFS/nodes/w.pbtxt" "the nodes with a new time"
