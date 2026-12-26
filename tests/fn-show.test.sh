# empiric fn show prints functions as node show prints nodes: the block of
# their fields, then the parts, an empty line between functions; only the parts
# asked for; or, with --field, a line per function, or per node of the callers
# and the body, each node once.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" fn show library/SquareOf)" "name         SquareOf
signature    (x: float) -> y: float
file         library/SquareOf/function.pbtxt
description  -

inputs
  x  float

outputs
  y  float

ret
  y  mul:z:0

callers
  nodes/y.pbtxt  SquareOf

body
  library/SquareOf/nodes/mul.pbtxt  Mul" "fn show"

expect_ok "$EMPIRIC" fn mk library/Fourth --input x:float
expect_ok "$EMPIRIC" node mk library/Fourth/nodes/a.pbtxt SquareOf --input x
expect_ok "$EMPIRIC" node mk library/Fourth/nodes/b.pbtxt SquareOf --input a
expect_ok "$EMPIRIC" fn ch library/Fourth --output y:float --ret y=b
expect "$("$EMPIRIC" fn show --callers --ret library/*)" "ret
  y  b:y:0

callers
-

ret
  y  mul:z:0

callers
  nodes/y.pbtxt                 SquareOf
  library/Fourth/nodes/a.pbtxt  SquareOf
  library/Fourth/nodes/b.pbtxt  SquareOf" "two functions, two parts"

tab=$(printf '\t')
expect "$("$EMPIRIC" fn show --field name,signature,callers --field file library/*)" \
    "Fourth${tab}(x: float) -> y: float${tab}0${tab}library/Fourth/function.pbtxt
SquareOf${tab}(x: float) -> y: float${tab}3${tab}library/SquareOf/function.pbtxt" "a line per function"
expect "$("$EMPIRIC" fn show --body --field name,op,file library/SquareOf library/SquareOf)" \
    "mul${tab}Mul${tab}library/SquareOf/nodes/mul.pbtxt" "a line per node, once"
expect "$("$EMPIRIC" fn show --callers --field name library/SquareOf | sort | tr '\n' ' ')" "a b y " \
    "the names of the callers"
expect "$("$EMPIRIC" fn show --field file "$VFS/library/SquareOf")" \
    "$VFS/library/SquareOf/function.pbtxt" "the file of an absolute path"

expect_error "op: no such field of a function: name, signature, callers, file, description" \
    "$EMPIRIC" fn show --field op library/SquareOf
expect_error "signature: no such field of a node: name, op, file" \
    "$EMPIRIC" fn show --body --field signature library/SquareOf
expect_error "not with --inputs" "$EMPIRIC" fn show --inputs --field name library/SquareOf
cd /
