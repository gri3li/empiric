# A function is functions/<f>.pbtxt, without its body, and functions/<f>/.
. "$(dirname "$0")/lib.sh"
start example/square.pbtxt
expect "$(names "$VFS/functions")" "SquareOf SquareOf.pbtxt" "functions/"
expect "$(grep -c node_def "$VFS/functions/SquareOf.pbtxt" || true)" "0" "node_def in SquareOf.pbtxt"
expect "$(names "$VFS/functions/SquareOf")" "mul.pbtxt" "the body"
