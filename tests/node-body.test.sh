# empiric node mk, ch and rm change the nodes of the body of a function as
# those of nodes/: checked first, with inputs in the short forms of the graph,
# and the ret of the function stays. A function of the graph is an op too.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
body=library/SquareOf/nodes
expect "$("$EMPIRIC" node mk --dry-run $body/n.pbtxt Neg --input mul | head -n 1)" "node {" \
    "a node of a body has no shebang"
[ ! -e $body/n.pbtxt ] || fail "--dry-run wrote n"
expect_ok "$EMPIRIC" node mk $body/n.pbtxt Neg --input mul
expect "$(field $body/n.pbtxt input)" "mul:z:0" "mul as an input of a body"
expect_error "mul:1: mul has 1 outputs, of its op Mul" "$EMPIRIC" node mk $body/q.pbtxt Neg --input mul:1
expect_note "q: takes x as int32, it is float" "$EMPIRIC" node mk --dry-run $body/q.pbtxt AddV2 --input x --input x --attr T=int32
expect_error "no function Nope; mkdir library/Nope makes it" "$EMPIRIC" node mk library/Nope/nodes/a.pbtxt NoOp
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt SquareOf --input y
expect "$(field nodes/z.pbtxt op)" "SquareOf" "a call of the function"
expect_error "an input of other nodes, which stay:
  $body/n.pbtxt" "$EMPIRIC" node rm $body/mul.pbtxt
expect_error "$body/mul.pbtxt: in the ret of the function SquareOf, which stays" \
    "$EMPIRIC" node rm --recursive $body/mul.pbtxt
expect_error "of another area" "$EMPIRIC" node rm $body/n.pbtxt nodes/z.pbtxt
expect_ok "$EMPIRIC" node ch $body/n.pbtxt --input 0=x
expect "$(field $body/n.pbtxt input)" "x" "an argument as an input"
expect_ok "$EMPIRIC" node rm $body/n.pbtxt
expect "$(names $body)" "mul.pbtxt" "the body after rm"
# In a body TensorFlow infers no attribute: node mk does, N and T of AddN
# here, in a function no node calls, which is checked by a call of its own.
expect_ok mkdir library/Twice
expect_ok put library/Twice/function.pbtxt 'signature { input_arg { name: "x" type: DT_FLOAT } output_arg { name: "y" type: DT_FLOAT } }
ret { key: "y" value: "x" }'
expect_ok "$EMPIRIC" node mk library/Twice/nodes/s.pbtxt AddN --input x --input x
grep -q 'key: "N" value { i: 2 }' library/Twice/nodes/s.pbtxt || fail "no N of s: $(cat library/Twice/nodes/s.pbtxt)"
grep -q 'key: "T" value { type: DT_FLOAT }' library/Twice/nodes/s.pbtxt || fail "no T of s"
expect_ok "$EMPIRIC" node mk library/Twice/nodes/t.pbtxt Neg --input s
expect "$(field library/Twice/nodes/t.pbtxt input)" "s:sum:0" "the output of AddN by its name"
