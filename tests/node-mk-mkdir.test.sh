# empiric node mk --mkdir makes the scopes of the node, and leaves no NoOp
# .keep in them: the node keeps them. A refused node makes none.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "Mul takes 2 inputs, the node has 1" "$EMPIRIC" node mk --mkdir nodes/a/b/q.pbtxt Mul --input y
[ ! -e nodes/a ] || fail "a refused node made its scope"
expect_ok "$EMPIRIC" node mk --mkdir --dry-run nodes/layer/sub/q.pbtxt Identity --input y
[ ! -e nodes/layer ] || fail "--dry-run made the scope"
expect_ok "$EMPIRIC" node mk --mkdir nodes/layer/sub/q.pbtxt Identity --input y
expect "$(names nodes/layer)" "sub" "the names in layer"
expect "$(names nodes/layer/sub)" "q.pbtxt" "the names in layer/sub"
grep -q '\.keep' graph.pbtxt && fail "a .keep is left: $(grep -n keep graph.pbtxt)"
expect "$("$EMPIRIC" node run nodes/layer/sub/q.pbtxt --input x=3)" "6" "q for x=3"
