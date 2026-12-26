# empiric node show shows an input that is no node of the graph as such, in the
# tree of the node and of one above it.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" node show --inputs nodes/no_input.pbtxt)" "inputs
└─ nodes/gone.pbtxt  no such node" "the inputs of no_input"
expect "$("$EMPIRIC" node show --inputs -R nodes/bad.pbtxt)" "inputs
└─ nodes/no_input.pbtxt  Neg
   └─ nodes/gone.pbtxt  no such node" "all the inputs of bad"
expect "$("$EMPIRIC" node show --inputs --field name,op nodes/no_input.pbtxt)" "gone	-" "the fields of gone"
