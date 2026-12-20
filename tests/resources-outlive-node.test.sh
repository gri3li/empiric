# An edit of the definition leaves the resources: a value outlives the removal of its
# node, and a node that declares it again finds it.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
on_server w/assign
expect_ok rm "$VFS/nodes/w/assign.pbtxt"
expect_ok rm "$VFS/nodes/w.pbtxt"
expect "$(names "$VFS/resources")" "dense v" "resources/ without w"
put "$VFS/nodes/w.pbtxt" 'op: "VarHandleOp"
attr { key: "dtype" value { type: DT_FLOAT } }
attr { key: "shape" value { shape { dim { size: 2 } } } }
attr { key: "shared_name" value { s: "w" } }'
expect "$(cat "$VFS/resources/w")" "[1 2]" "w"
