# A scope is a directory, next to a node of its name.
. "$(dirname "$0")/lib.sh"
start test/data/scopes.pbtxt
expect "$(names "$VFS/nodes")" "layer layer.pbtxt x.pbtxt" "nodes/"
expect "$(names "$VFS/nodes/layer")" "c.pbtxt mul.pbtxt" "nodes/layer/"
