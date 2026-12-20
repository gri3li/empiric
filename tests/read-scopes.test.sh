# A scope is a directory, next to a node of its name.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
expect "$(names "$VFS/nodes")" "layer layer.pbtxt tmp x.pbtxt" "nodes/, tmp always there"
expect "$(names "$VFS/nodes/layer")" "c.pbtxt mul.pbtxt" "nodes/layer/"
