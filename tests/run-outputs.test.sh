# --output prints more outputs, each as <name>:<n> = <value>.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 --output w 2>/dev/null)" "y:0 = 6
w:0 = 2" "y and w"
