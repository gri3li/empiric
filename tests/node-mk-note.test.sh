# empiric node mk makes a node that does not fit its inputs, and says in a note
# what does not fit: a change of another node may mend it.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=1'
expect_note "z: inputs disagree on T: y is float, c is int32" "$EMPIRIC" node mk nodes/z.pbtxt AddN --input y --input c
[ -e nodes/z.pbtxt ] || fail "no z"
expect_error "nodes/z.pbtxt: takes c as float, it is int32" "$EMPIRIC" check
expect_ok "$EMPIRIC" node ch nodes/c.pbtxt --attr dtype=float
expect_ok "$EMPIRIC" check
