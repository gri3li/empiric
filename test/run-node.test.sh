# empiric run prints the output of a node, fed with -i.
. "$(dirname "$0")/lib.sh"
start
expect "$("$EMPIRIC" run "$VFS/nodes/y.pbtxt" -i x=3 2>/dev/null)" "6" "y"
