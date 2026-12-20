# A node file is its NodeDef in the text format.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(field "$VFS/nodes/y.pbtxt" name)" "y" "the name"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "Mul" "the op"
expect "$(field "$VFS/nodes/y.pbtxt" input)" "x w" "the inputs"
