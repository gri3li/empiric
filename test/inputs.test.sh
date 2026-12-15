# empiric node inputs prints the files of the inputs of a node.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node inputs nodes/y.pbtxt | tr '\n' ' ')" "nodes/x.pbtxt nodes/w.pbtxt " "the inputs of y"
