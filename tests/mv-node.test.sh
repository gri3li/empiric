# mv of a node renames it, and the inputs of the others follow.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok mv "$VFS/nodes/x.pbtxt" "$VFS/nodes/in.pbtxt"
expect "$(field "$VFS/nodes/y.pbtxt" input)" "in w" "the inputs of y"
