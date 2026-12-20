# A run of a placeholder with no value says to give it with --input, of its
# type, and its shape when known.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "hint: --input x=<float>" "$EMPIRIC" node run nodes/y.pbtxt
expect_ok "$EMPIRIC" node mk nodes/k.pbtxt Placeholder --attr dtype=int32 --attr 'shape=[? 3]'
expect_error "hint: --input k=<int32 [? 3]>" "$EMPIRIC" node run nodes/k.pbtxt
