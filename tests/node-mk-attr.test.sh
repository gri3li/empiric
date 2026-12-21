# empiric node mk refuses an attribute the op has not, and names those it has.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "Mul has no attribute foo; it has T" "$EMPIRIC" node mk nodes/z.pbtxt Mul --input x --input w --attr foo=1
