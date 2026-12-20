# empiric node ch refuses an index of no input and says which there are.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "y has 2 inputs, 0 to 1" "$EMPIRIC" node ch nodes/y.pbtxt --input 5=x
