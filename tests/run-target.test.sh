# A node with no outputs runs and prints nothing; its change is in the resources.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
expect "$("$EMPIRIC" node run "$VFS/nodes/w/assign.pbtxt" 2>/dev/null)" "" "w/assign"
expect "$(cat "$VFS/resources/w")" "[1 2]" "w"
