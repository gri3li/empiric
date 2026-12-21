# empiric node show prints a node: its fields, a field a line, then its
# inputs, its consumers and its feeds, each drawn as a tree.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node show nodes/y.pbtxt)" "name    y
op      Mul
type    float
shape   -
device  -
comment -

inputs
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/w.pbtxt  Const float

consumers
-

feeds
└─ nodes/x.pbtxt  Placeholder float" "y"
expect "$("$EMPIRIC" node show --consumers nodes/x.pbtxt nodes/w.pbtxt)" "consumers
└─ nodes/y.pbtxt  Mul float

consumers
└─ nodes/y.pbtxt  Mul float" "the consumers of x and w"
expect "$("$EMPIRIC" node show --field file "$VFS/nodes/w.pbtxt")" "$VFS/nodes/w.pbtxt" \
    "absolute as given"
if "$EMPIRIC" node show nodes/y.pbtxt | grep -q '^file'; then
    fail "a file in the block: --field file gives it"
fi
