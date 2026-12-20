# mv of a directory renames the scope; the node of its old name stays, and
# its inputs follow.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
expect_ok mv "$VFS/nodes/layer" "$VFS/nodes/block"
expect "$(names "$VFS/nodes")" "block layer.pbtxt tmp x.pbtxt" "nodes/, tmp always there"
expect "$(field "$VFS/nodes/layer.pbtxt" input)" "block/mul ^x" "the inputs of layer"
