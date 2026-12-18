# empiric node show shows a node in the body of a function among the nodes of
# that body; an argument has no file and is no input.
. "$(dirname "$0")/lib.sh"
start example/square.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" node show -o name,op,file functions/SquareOf/mul.pbtxt)" \
    "$(printf 'mul\tMul\tfunctions/SquareOf/mul.pbtxt')" "the node mul of SquareOf"
expect "$("$EMPIRIC" node show --inputs functions/SquareOf/mul.pbtxt)" "inputs
-" "the inputs of mul, arguments only"
