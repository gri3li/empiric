# The type of a chain is changed a node at a time, in any order: the graph is
# broken between, and saved so.
. "$(dirname "$0")/lib/lib.sh"
cat >"$WORK/chain.pbtxt" <<'EOF'
node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
node { name: "b" op: "Neg" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
node { name: "a" op: "Neg" input: "b" attr { key: "T" value { type: DT_FLOAT } } }
EOF
start "$WORK/chain.pbtxt"
expect_ok sed -i 's/DT_FLOAT/DT_DOUBLE/' "$VFS/nodes/a.pbtxt"
expect_error "nodes/a.pbtxt: takes b as double, it is float" "$EMPIRIC" check "$VFS"
grep -q DT_DOUBLE "$GRAPH" || fail "the change of a is not saved"
expect_ok sed -i 's/DT_FLOAT/DT_DOUBLE/' "$VFS/nodes/b.pbtxt" "$VFS/nodes/x.pbtxt"
expect_ok "$EMPIRIC" check "$VFS"
expect "$("$EMPIRIC" node run "$VFS/nodes/a.pbtxt" --input x=1.5)" "1.5" "a of double"
