# sed -i changes a node, through a draft that it renames over the node.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok sed -i 's/op: "Mul"/op: "Add"/' "$VFS/nodes/y.pbtxt"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Add" "the op of y"
expect "$(names "$VFS/nodes")" "tmp w.pbtxt x.pbtxt y.pbtxt" "no draft is left"
