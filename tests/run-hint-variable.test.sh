# A run that reads a variable with no value names the node that sets it, for
# a VariableV2 and for a resource variable.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
cd "$VFS"
expect_error "hint: v has no value yet: run nodes/v/assign.pbtxt first" "$EMPIRIC" node run nodes/v.pbtxt
expect_ok "$EMPIRIC" node mk nodes/r.pbtxt ReadVariableOp --input w --attr dtype=float
expect_error "hint: w has no value yet: run nodes/w/assign.pbtxt first" "$EMPIRIC" node run nodes/r.pbtxt
expect_ok "$EMPIRIC" node run nodes/w/assign.pbtxt
expect "$("$EMPIRIC" node run nodes/r.pbtxt)" "[1 2]" "w after its assign"
