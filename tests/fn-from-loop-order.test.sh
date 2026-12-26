# empiric fn mk --from-loop keeps the variables of a loop in their order, the
# order of the loop_vars of tf.while_loop, with the values it takes from out
# of the loop last: the pass of TensorFlow orders them by the names of their
# Enter nodes, so loop/Enter_10 came before loop/Enter_2. The outputs that
# the graph takes follow, and it computes the same.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/loop-many.pbtxt
cd "$VFS"
before=$("$EMPIRIC" node run nodes/out10.pbtxt --input x=1)
expect_ok "$EMPIRIC" fn mk library/Loop --from-loop nodes/loop
expect "$(grep 'input:' nodes/loop.pbtxt | tr -d ' "' | tr '\n' ' ')" \
    "input:v0 input:v1 input:v2 input:v3 input:v4 input:v5 input:v6 input:v7 input:v8 input:v9 input:v10 input:x " \
    "the inputs of the While"
expect "$("$EMPIRIC" fn show --field signature library/Loop)" \
    "(v0: float, v1: float, v2: float, v3: float, v4: float, v5: float, v6: float, v7: float, v8: float, v9: float, v10: float, x: float) -> v0: float, v1: float, v2: float, v3: float, v4: float, v5: float, v6: float, v7: float, v8: float, v9: float, v10: float, x: float" \
    "the signature of the body"
expect "$(sed -n 's/^  input: //p' nodes/out10.pbtxt)" '"loop:10"' "out10 takes the output of v10"
expect "$("$EMPIRIC" node run nodes/out10.pbtxt --input x=1)" "$before" "out10 after the While"
cd /
# A node of its condition has a control input of an argument, which is right.
expect "$("$EMPIRIC" check "$VFS")" "" "the check of the graph with the loop"
