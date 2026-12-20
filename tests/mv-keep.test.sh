# mv of a node or a scope into a scope that mkdir made removes the NoOp .keep
# of that scope, as node mk does: the node keeps it now.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
expect_ok mkdir "$VFS/nodes/block"
expect_ok mv "$VFS/nodes/x.pbtxt" "$VFS/nodes/block/x.pbtxt"
expect "$(names "$VFS/nodes/block")" "x.pbtxt" "nodes/block/ after mv of a node"
expect "$(field "$VFS/nodes/layer.pbtxt" input)" "layer/mul ^block/x" "the inputs of layer"
expect_ok mkdir "$VFS/nodes/outer"
expect_ok mkdir "$VFS/nodes/outer/inner"
expect_ok mv "$VFS/nodes/layer" "$VFS/nodes/outer/inner/layer"
expect "$(names "$VFS/nodes/outer")" "inner" "nodes/outer/ after mv of a scope"
expect "$(names "$VFS/nodes/outer/inner")" "layer" "nodes/outer/inner/ after mv of a scope"
# An empty scope moved into another keeps its own .keep, or it would be gone.
expect_ok mkdir "$VFS/nodes/empty"
expect_ok mv "$VFS/nodes/empty" "$VFS/nodes/block/empty"
expect "$(names "$VFS/nodes/block/empty")" ".keep.pbtxt" "nodes/block/empty/"
