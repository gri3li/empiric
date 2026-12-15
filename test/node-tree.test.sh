# empiric node tree shows the inputs as a tree: a node met before once.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN -i y -i y -i ^w
expect "$("$EMPIRIC" node tree nodes/z.pbtxt)" "z  AddN float
├─ y  Mul float
│  ├─ x  Placeholder float
│  └─ w  Const float
├─ y (↑)
└─ ^w (↑)" "the tree of z"
expect "$("$EMPIRIC" node tree -d 1 nodes/z.pbtxt)" "z  AddN float
├─ y  Mul float …
├─ y (↑)
└─ ^w  Const float" "the tree of z to depth 1"
expect "$("$EMPIRIC" node tree --down nodes/x.pbtxt)" "x  Placeholder float
└─ y  Mul float
   └─ z  AddN float" "the consumers of x"
expect_error "nodes/q.pbtxt: no such node in the graph" "$EMPIRIC" node tree nodes/q.pbtxt
