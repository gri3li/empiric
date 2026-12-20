# empiric node mk makes a Const from the text of a tensor, its dtype guessed.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[1 2]'
expect "$("$EMPIRIC" node run nodes/c.pbtxt)" "[1 2]" "the value of c"
grep -q 'int_val: 1' nodes/c.pbtxt || fail "the value of c is not as int_val"
