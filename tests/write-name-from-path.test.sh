# The path is the name: cp of a node makes a node of the new name.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok cp "$VFS/nodes/y.pbtxt" "$VFS/nodes/y2.pbtxt"
expect "$(field "$VFS/nodes/y2.pbtxt" name)" "y2" "the name of the copy"
