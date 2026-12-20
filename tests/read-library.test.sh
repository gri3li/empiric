# A function is a directory of library/, as the graph: function.pbtxt, the
# function without its body, and nodes/, its body.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
expect "$(names "$VFS/library")" "SquareOf" "library/"
expect "$(names "$VFS/library/SquareOf")" "function.pbtxt nodes" "a function"
expect "$(grep -c node_def "$VFS/library/SquareOf/function.pbtxt" || true)" "0" \
    "node_def in function.pbtxt"
expect "$(names "$VFS/library/SquareOf/nodes")" "mul.pbtxt" "the body"
