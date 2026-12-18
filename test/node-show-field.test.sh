# empiric node show -o prints the values of fields, a line per node: the node
# itself, or the nodes of the parts given.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node show -o name,op nodes/y.pbtxt)" "$(printf 'y\tMul')" "the name and op of y"
expect "$("$EMPIRIC" node show -o name -o device nodes/x.pbtxt nodes/x.pbtxt)" "$(printf 'x\t-')" \
    "x given twice, once"
expect "$("$EMPIRIC" node show -o file --inputs "$VFS/nodes/y.pbtxt")" "$VFS/nodes/x.pbtxt
$VFS/nodes/w.pbtxt" "absolute as given"
expect_error "nope not in" "$EMPIRIC" node show -o nope nodes/y.pbtxt
