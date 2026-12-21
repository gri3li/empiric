# empiric node show shows a node in the body of a function among the nodes of
# that body; an argument has no file and is no input.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" node show --field name,op,file library/SquareOf/nodes/mul.pbtxt)" \
    "$(printf 'mul\tMul\tlibrary/SquareOf/nodes/mul.pbtxt')" "the node mul of SquareOf"
expect "$("$EMPIRIC" node show --inputs library/SquareOf/nodes/mul.pbtxt)" "inputs
-" "the inputs of mul, arguments only"
