# empiric node show --field prints the values of fields, a line per node: the node
# itself, or the nodes of the parts given.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node show --field name,op nodes/y.pbtxt)" "$(printf 'y\tMul')" "the name and op of y"
expect "$("$EMPIRIC" node show --field name --field device nodes/x.pbtxt nodes/x.pbtxt)" "$(printf 'x\t-')" \
    "x given twice, once"
expect "$("$EMPIRIC" node show --field file --inputs "$VFS/nodes/y.pbtxt")" "$VFS/nodes/x.pbtxt
$VFS/nodes/w.pbtxt" "absolute as given"
expect_error "nope not in" "$EMPIRIC" node show --field nope nodes/y.pbtxt
expect "$("$EMPIRIC" node show --field file,op,type $(find nodes -name '*.pbtxt' | sort))" \
    "$(printf 'nodes/w.pbtxt\tConst\tfloat\nnodes/x.pbtxt\tPlaceholder\tfloat\nnodes/y.pbtxt\tMul\tfloat')" \
    "a table of the files of find, as README.md tells"
