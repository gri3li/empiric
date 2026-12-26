# empiric fn mk --from-loop makes a While of a loop of control flow v1, with a
# function for its body and one for its condition: the run gives what it gave,
# and the tf.cond in the body becomes an If with a function per branch.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/loop.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=2)" "6" "the run before"
expect_error "no loop in y" "$EMPIRIC" fn mk library/F --from-loop nodes/y
expect_error "only with --from-loop" "$EMPIRIC" fn mk library/Loop --cond C
expect_error "--from or --from-loop, not both" "$EMPIRIC" fn mk library/Loop --from nodes/loop --from-loop nodes/loop
expect_error "a node y exists; --call names the call" "$EMPIRIC" fn mk library/Loop --from-loop nodes/loop --call y
expect "$("$EMPIRIC" fn mk --dry-run library/Loop --from-loop nodes/loop | grep -v '^mk library/.*/nodes/' | grep -v '^rm ')" "mk library/Loop/function.pbtxt
mk library/Loop_cond/function.pbtxt
mk library/Loop_if_else_branch_0/function.pbtxt
mk library/Loop_if_then_branch_0/function.pbtxt
mk nodes/loop.pbtxt
ch nodes/y.pbtxt" "--dry-run"
[ ! -e library/Loop ] || fail "--dry-run made Loop"
expect_error "LoopCond is an op of TensorFlow" "$EMPIRIC" fn mk library/Other --from-loop nodes/loop --cond LoopCond
expect_ok "$EMPIRIC" fn mk library/Loop --from-loop nodes/loop
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=2)" "6" "the run after"
expect "$(field nodes/loop.pbtxt op)" "While" "the call"
expect "$(field nodes/loop.pbtxt input)" "i0 one n x" "the inputs of the While"
expect "$(field nodes/y.pbtxt input)" "loop:1" "y takes the While"
[ ! -e nodes/loop ] || fail "the nodes of the loop stay: $(names nodes/loop)"
expect "$("$EMPIRIC" fn show --field name,signature library/*)" "$(printf '%s\n' \
    'Loop	(i0: int32, one: float, n: int32, x: float) -> i0: int32, one: float, n: int32, x: float' \
    'Loop_cond	(i0: int32, one: float, n: int32, x: float) -> cond: bool' \
    'Loop_if_else_branch_0	(arg0: float, arg1: float) -> retval0: float' \
    'Loop_if_then_branch_0	(arg0: float, arg1: float) -> retval0: float')" "the functions"
expect "$(names library/Loop_cond/nodes)" "Less.pbtxt" "the condition"
expect "$(field library/Loop_cond/nodes/Less.pbtxt input)" "i0 n" "the arguments in the condition"
expect_error "library/Loop: the function exists" "$EMPIRIC" fn mk library/Loop --from-loop nodes/loop
expect_error "no loop in loop" "$EMPIRIC" fn mk library/Again --from-loop nodes/loop
