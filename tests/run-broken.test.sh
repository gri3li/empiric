# A run that needs something broken fails, and the error names it.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
expect_error "Unknown input node 'gone'" "$EMPIRIC" node run nodes/no_input.pbtxt
expect_error "'no_input': Unknown input node 'gone'" "$EMPIRIC" node run nodes/bad.pbtxt
expect_error "NoSuchOp" "$EMPIRIC" node run nodes/no_op.pbtxt
expect_error "Gone" "$EMPIRIC" node run nodes/no_function.pbtxt --input x=3
expect_error "wrong_type" "$EMPIRIC" node run nodes/wrong_type.pbtxt --input x=3
expect_error "gone" "$EMPIRIC" node run nodes/wrong_function.pbtxt --input x=3
expect_error "no node nothing" "$EMPIRIC" node run nodes/w.pbtxt --output nothing
