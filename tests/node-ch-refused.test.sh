# empiric node ch prints why TensorFlow refuses a change, and leaves the node.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr value=1
expect_error "y: inputs disagree on T: x is float, c is int32" "$EMPIRIC" node ch nodes/y.pbtxt --input 1=c
expect "$(field nodes/y.pbtxt input)" "x w" "the inputs of y"
