# A new .pbtxt in nodes/ adds a node.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "AddN" input: "y" input: "w"'
expect "$(field "$VFS/nodes/z.pbtxt" op)" "AddN" "the op of z"
