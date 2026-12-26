# empiric fn shows, makes, changes and removes the functions of a graph, each
# checked as empiricd checks it before a file is written; mv renames one.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect_error "no function Nope; empiric fn mk makes it" "$EMPIRIC" fn show library/Nope

expect_error "y: an output returns nothing" "$EMPIRIC" fn mk library/Twice --input x:float --output y:float
expect_error "MatMul is an op of TensorFlow" "$EMPIRIC" fn mk library/MatMul
expect_error "the function exists" "$EMPIRIC" fn mk library/SquareOf
expect "$("$EMPIRIC" fn mk --dry-run library/Twice --input x:float --output y:float --ret y=x | head -n 1)" "signature {" "--dry-run"
[ ! -e library/Twice ] || fail "--dry-run made Twice"
expect_ok "$EMPIRIC" fn mk library/Twice --input x:float --output y:float --ret y=x
expect_ok "$EMPIRIC" node mk library/Twice/nodes/s.pbtxt AddN --input x --input x
expect_ok "$EMPIRIC" fn ch library/Twice --ret y=s
grep -q 'value: "s:sum:0"' library/Twice/function.pbtxt || fail "the ret is not of s"
expect_error "no output z" "$EMPIRIC" fn ch library/Twice --ret z=s
expect_ok "$EMPIRIC" fn ch library/Twice --output z:float --ret z=x
expect_ok "$EMPIRIC" fn ch library/Twice --rm-output z

expect_ok mv library/Twice library/Doubled
expect "$(names library)" "Doubled SquareOf" "library/ after mv"
expect_ok "$EMPIRIC" node mk nodes/d.pbtxt Doubled --input x
expect_ok mv library/Doubled library/Twice
expect "$(field nodes/d.pbtxt op)" "Twice" "the call follows the move"

expect_error "Twice: called by nodes, which stay:
  nodes/d.pbtxt
hint: --recursive removes them too" "$EMPIRIC" fn rm library/Twice
expect "$("$EMPIRIC" fn rm --recursive --dry-run library/Twice)" "nodes/d.pbtxt
library/Twice/nodes/s.pbtxt
library/Twice/" "fn rm -rn"
expect_ok "$EMPIRIC" fn rm --recursive library/Twice
expect "$(names library)" "SquareOf" "library/ after fn rm"
expect "$(names nodes)" "x.pbtxt y.pbtxt" "nodes/ after fn rm -r"
