# empiric fn mk --from turns a scope in the body of a loop of control flow v1
# into a function: the edge from a NextIteration to its Merge goes to the next
# iteration, so the nodes of the loop that the scope feeds through it are not
# between nodes of the scope. The graph computes the same after.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/loop.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" node mk --mkdir nodes/loop/body/neg.pbtxt Neg --input loop/Identity_1
expect_ok "$EMPIRIC" node mk nodes/loop/body/twice.pbtxt AddN --input loop/body/neg --input loop/body/neg
expect_ok "$EMPIRIC" node ch nodes/loop/NextIteration_1.pbtxt --input 0=loop/body/twice
before=$("$EMPIRIC" node run nodes/y.pbtxt --input x=2)
expect_ok "$EMPIRIC" fn mk library/Body --from nodes/loop/body
expect "$("$EMPIRIC" node show --field op nodes/loop/body.pbtxt)" "Body" "the call in place of the scope"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=2)" "$before" "y after the function"
cd /
