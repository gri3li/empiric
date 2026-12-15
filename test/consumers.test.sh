# empiric node consumers prints the files of the nodes that take a node as an
# input; a node no one takes gives nothing.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node consumers nodes/x.pbtxt | tr '\n' ' ')" "nodes/y.pbtxt " "the consumers of x"
expect "$("$EMPIRIC" node consumers nodes/y.pbtxt)" "" "the consumers of y"
