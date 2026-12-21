# empiric node show draws the inputs and the consumers as a tree, one level
# by default, --level levels, --recursive all; a node shown before is (↑), not opened
# again.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN --input y --input y --input ^w
expect "$("$EMPIRIC" node show --inputs nodes/z.pbtxt)" "inputs
├─ nodes/y.pbtxt  Mul float …
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt  Const float" "the inputs of z"
expect "$("$EMPIRIC" node show --recursive --inputs nodes/z.pbtxt)" "inputs
├─ nodes/y.pbtxt  Mul float
│  ├─ nodes/x.pbtxt  Placeholder float
│  └─ nodes/w.pbtxt  Const float
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt (↑)" "all the inputs of z"
expect "$("$EMPIRIC" node show --level 2 --inputs nodes/z.pbtxt)" \
    "$("$EMPIRIC" node show --recursive --inputs nodes/z.pbtxt)" "two levels are all"
expect "$("$EMPIRIC" node show --recursive --consumers nodes/x.pbtxt)" "consumers
└─ nodes/y.pbtxt  Mul float
   └─ nodes/z.pbtxt  AddN float" "the consumers of x"
expect "$(cd nodes && "$EMPIRIC" node show --consumers x.pbtxt)" "consumers
└─ y.pbtxt  Mul float …" "relative to the working directory"
expect "$("$EMPIRIC" node show --recursive --inputs --input x=3 nodes/y.pbtxt)" "inputs
├─ nodes/x.pbtxt  Placeholder float (fed)
└─ nodes/w.pbtxt  Const float" "x given"
expect_error "-L and -R: one or the other" "$EMPIRIC" node show --recursive --level 2 nodes/y.pbtxt
