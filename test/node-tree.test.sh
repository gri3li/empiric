# empiric node tree shows the files of the inputs as a tree: a node met before
# once.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN -i y -i y -i ^w
expect "$("$EMPIRIC" node tree nodes/z.pbtxt)" "nodes/z.pbtxt  AddN float
├─ nodes/y.pbtxt  Mul float
│  ├─ nodes/x.pbtxt  Placeholder float
│  └─ nodes/w.pbtxt  Const float
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt (↑)" "the tree of z"
expect "$("$EMPIRIC" node tree -d 1 nodes/z.pbtxt)" "nodes/z.pbtxt  AddN float
├─ nodes/y.pbtxt  Mul float …
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt  Const float" "the tree of z to depth 1"
expect "$("$EMPIRIC" node tree --down nodes/x.pbtxt)" "nodes/x.pbtxt  Placeholder float
└─ nodes/y.pbtxt  Mul float
   └─ nodes/z.pbtxt  AddN float" "the consumers of x"
expect "$(cd nodes && "$EMPIRIC" node tree -d 0 y.pbtxt)" "y.pbtxt  Mul float …" \
    "relative to the working directory"
expect_error "nodes/q.pbtxt: no such node in the graph" "$EMPIRIC" node tree nodes/q.pbtxt
expect_ok "$EMPIRIC" node mk -m nodes/s/a.pbtxt Identity -i x
expect_ok "$EMPIRIC" node mk nodes/s/b.pbtxt Neg -i s/a
expect "$("$EMPIRIC" node tree nodes/s)" "nodes/s/b.pbtxt  Neg float
└─ nodes/s/a.pbtxt  Identity float
   └─ nodes/x.pbtxt  Placeholder float" "the trees of the scope s"
expect "$("$EMPIRIC" node tree --down nodes/s/)" "nodes/s/a.pbtxt  Identity float
└─ nodes/s/b.pbtxt  Neg float" "the trees of the scope s down"
expect "$("$EMPIRIC" node tree -d 0 nodes)" "nodes/z.pbtxt  AddN float …
nodes/s/b.pbtxt  Neg float …" "the trees of the graph"
expect_error "nodes/u: no nodes in it" "$EMPIRIC" node tree nodes/u
