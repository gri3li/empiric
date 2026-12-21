# empiric fn lists, shows, makes, changes, renames and removes the functions
# of a graph, each checked as empiricd checks it before a file is written.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" fn ls)" "$(printf 'SquareOf\t(x: float) -> y: float\t1')" "fn ls"
out=$("$EMPIRIC" fn show SquareOf)
expect "$(echo "$out" | head -n 1)" "SquareOf(x: float) -> y: float" "the signature"
echo "$out" | grep -qx '  y  mul:z:0' || fail "no ret: $out"
echo "$out" | grep -qx '  nodes/y.pbtxt' || fail "no call: $out"
echo "$out" | grep -qx '  library/SquareOf/nodes/mul.pbtxt  Mul' || fail "no body: $out"
expect_error "no function Nope; empiric fn mk makes it" "$EMPIRIC" fn show Nope

expect_error "y: an output returns nothing" "$EMPIRIC" fn mk Twice --input x:float --output y:float
expect_error "MatMul is an op of TensorFlow" "$EMPIRIC" fn mk MatMul
expect_error "the function exists" "$EMPIRIC" fn mk SquareOf
expect "$("$EMPIRIC" fn mk --dry-run Twice --input x:float --output y:float --ret y=x | head -n 1)" "signature {" "--dry-run"
[ ! -e library/Twice ] || fail "--dry-run made Twice"
expect_ok "$EMPIRIC" fn mk Twice --input x:float --output y:float --ret y=x
expect_ok "$EMPIRIC" node mk library/Twice/nodes/s.pbtxt AddN --input x --input x
expect_ok "$EMPIRIC" fn ch Twice --ret y=s
grep -q 'value: "s:sum:0"' library/Twice/function.pbtxt || fail "the ret is not of s"
expect_error "no output z" "$EMPIRIC" fn ch Twice --ret z=s
expect_ok "$EMPIRIC" fn ch library/Twice --output z:float --ret z=x
expect_ok "$EMPIRIC" fn ch Twice --rm-output z

expect_error "Square: an op of TensorFlow" "$EMPIRIC" fn mv Twice Square
expect_ok "$EMPIRIC" fn mv Twice Doubled
expect "$(names library)" "Doubled SquareOf" "library/ after mv"
expect_ok "$EMPIRIC" node mk nodes/d.pbtxt Doubled --input x
expect_ok "$EMPIRIC" fn mv Doubled Twice
expect "$(field nodes/d.pbtxt op)" "Twice" "the call follows the move"

expect_error "Twice: called by nodes, which stay:
  nodes/d.pbtxt
hint: --recursive removes them too" "$EMPIRIC" fn rm Twice
expect "$("$EMPIRIC" fn rm --recursive --dry-run Twice)" "nodes/d.pbtxt
library/Twice/nodes/s.pbtxt
library/Twice/" "fn rm -rn"
expect_ok "$EMPIRIC" fn rm --recursive Twice
expect "$(names library)" "SquareOf" "library/ after fn rm"
expect "$(names nodes)" "tmp x.pbtxt y.pbtxt" "nodes/ after fn rm -r"
