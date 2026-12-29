# empiric node run prints the output of a node, fed with -i; - is stdin.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "y"
expect "$(echo '[5,6]' | "$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=@- 2>/dev/null)" "[10 12]" "stdin"
