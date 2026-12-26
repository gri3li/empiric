# empiric fn mk --from makes a function of the nodes of a scope, with a call in
# their place: the run gives what it gave, and what a function cannot hold,
# a variable here, stays in the graph.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk --mkdir nodes/layer/m.pbtxt Mul --input x --input w
expect_ok "$EMPIRIC" node mk nodes/layer/n.pbtxt Neg --input layer/m
expect_ok "$EMPIRIC" node mk nodes/layer/v.pbtxt VariableV2 --attr shape='[]' --attr dtype=float
expect_ok "$EMPIRIC" node mk nodes/out.pbtxt Identity --input layer/n
expect_ok "$EMPIRIC" node mk nodes/after.pbtxt NoOp --input ^layer/m
before=$("$EMPIRIC" node run nodes/out.pbtxt --input x=3)
expect "$("$EMPIRIC" fn mk --dry-run library/Layer --from nodes/layer)" "mk library/Layer/function.pbtxt
mk library/Layer/nodes/m.pbtxt
mk library/Layer/nodes/n.pbtxt
mk nodes/layer.pbtxt
rm nodes/layer/m.pbtxt
rm nodes/layer/n.pbtxt
ch nodes/out.pbtxt
ch nodes/after.pbtxt" "--dry-run"
[ ! -e library/Layer ] || fail "--dry-run made Layer"
expect_error "a node y exists; --call names the call" "$EMPIRIC" fn mk library/Layer --from nodes/layer --call y
expect_error "no --input, --output or --ret" "$EMPIRIC" fn mk library/Layer --from nodes/layer --input x:float
expect_ok "$EMPIRIC" fn mk library/Layer --from nodes/layer
expect "$("$EMPIRIC" node run nodes/out.pbtxt --input x=3)" "$before" "the run after"
expect "$("$EMPIRIC" fn show --field name,signature,callers library/*)" "$(printf 'Layer\t(x: float, w: float) -> n: float\t1')" "the function"
expect "$(field nodes/layer.pbtxt input)" "x w" "the inputs of the call"
expect "$(field nodes/out.pbtxt input)" "layer" "out takes the call"
expect "$(field nodes/after.pbtxt input)" "^layer" "a control input on the call"
expect "$(names nodes/layer)" "v.pbtxt" "the variable stays"
expect "$(names library/Layer/nodes)" "m.pbtxt n.pbtxt" "the body"

# A node out of the scope between two of it would make a cycle.
expect_ok "$EMPIRIC" node mk --mkdir nodes/s/a.pbtxt Neg --input x
expect_ok "$EMPIRIC" node mk nodes/mid.pbtxt Neg --input s/a
expect_ok "$EMPIRIC" node mk nodes/s/b.pbtxt Neg --input mid
expect_error "mid is between nodes of s" "$EMPIRIC" fn mk library/S --from nodes/s
expect_error "no node of layer to move into a function: a function holds none of its nodes, such as layer/v" \
    "$EMPIRIC" fn mk library/V --from nodes/layer --call vcall
