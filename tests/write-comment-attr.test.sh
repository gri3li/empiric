# A comment as the attribute _comment, written as it is, survives the check of
# the definition: TensorFlow does not check the attributes that start with _. The
# file shows it as lines of # above the node.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/y.pbtxt" 'op: "Mul" input: "x" input: "w" attr { key: "_comment" value { s: "y is x times w" } }'
expect "$(sed -n 3p "$VFS/nodes/y.pbtxt")" "# y is x times w" "the comment of y"
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "AddV2" input: "y" input: "w" attr { key: "_comment" value { s: "new" } }'
expect "$(sed -n 3p "$VFS/nodes/z.pbtxt")" "# new" "the comment of z"
