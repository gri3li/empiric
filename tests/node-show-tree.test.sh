# empiric node show draws the inputs and the consumers as a tree, one level
# by default, -L levels, -R all; a node shown before is (↑), not opened
# again.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN -i y -i y -i ^w
expect "$("$EMPIRIC" node show --inputs nodes/z.pbtxt)" "inputs
├─ nodes/y.pbtxt  Mul float …
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt  Const float" "the inputs of z"
expect "$("$EMPIRIC" node show -R --inputs nodes/z.pbtxt)" "inputs
├─ nodes/y.pbtxt  Mul float
│  ├─ nodes/x.pbtxt  Placeholder float
│  └─ nodes/w.pbtxt  Const float
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt (↑)" "all the inputs of z"
expect "$("$EMPIRIC" node show -L 2 --inputs nodes/z.pbtxt)" \
    "$("$EMPIRIC" node show -R --inputs nodes/z.pbtxt)" "two levels are all"
expect "$("$EMPIRIC" node show -R --consumers nodes/x.pbtxt)" "consumers
└─ nodes/y.pbtxt  Mul float
   └─ nodes/z.pbtxt  AddN float" "the consumers of x"
expect "$(cd nodes && "$EMPIRIC" node show --consumers x.pbtxt)" "consumers
└─ y.pbtxt  Mul float …" "relative to the working directory"
expect "$("$EMPIRIC" node show -R --inputs -i x=3 nodes/y.pbtxt)" "inputs
├─ nodes/x.pbtxt  Placeholder float (fed)
└─ nodes/w.pbtxt  Const float" "x given"
expect_error "-L and -R: one or the other" "$EMPIRIC" node show -R -L 2 nodes/y.pbtxt
