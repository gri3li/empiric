# mkdir makes a scope, kept by a NoOp <scope>/.keep.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok mkdir "$VFS/nodes/layer"
expect "$(names "$VFS/nodes/layer")" ".keep.pbtxt" "nodes/layer/"
expect "$(field "$VFS/nodes/layer/.keep.pbtxt" op)" "NoOp" "the op of .keep"
