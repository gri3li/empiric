# A run of a placeholder with no value says to give it with --input.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_error "hint: --input x=..." "$EMPIRIC" node run nodes/y.pbtxt
