# empiric node show takes the type of a node from the output of its op: an op
# with no outputs has none, though it has a T; a handle is a resource, with no
# shape, though its value has one.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/v.pbtxt VarHandleOp -a dtype=float -a 'shape=[]'
expect_ok "$EMPIRIC" node mk nodes/a.pbtxt AssignVariableOp -i v -i w -a dtype=float
expect "$("$EMPIRIC" node show -o name,type,shape nodes/v.pbtxt nodes/a.pbtxt nodes/y.pbtxt)" \
    "$(printf 'v\tresource\t-\na\t-\t-\ny\tfloat\t-')" "v, a and y"
