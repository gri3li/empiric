# empiric node mk makes a node file that runs: the types of AddN come from its
# inputs.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN --input y --input w
expect "$(field nodes/z.pbtxt op)" "AddN" "the op of z"
expect "$("$EMPIRIC" node run nodes/z.pbtxt --input x=3)" "8" "z for x=3"
