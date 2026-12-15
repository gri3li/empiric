# empiric node consumers --recursive gives the consumers of the consumers too, through
# scopes and control inputs, each once, in the order of the graph.
. "$(dirname "$0")/lib.sh"
start test/data/scopes.pbtxt
cd "$VFS/nodes"
expect "$("$EMPIRIC" node consumers layer/c.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt " "the consumers of layer/c"
expect "$("$EMPIRIC" node consumers --recursive layer/c.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt layer.pbtxt " "the consumers of layer/c, --recursive"
expect "$("$EMPIRIC" node consumers x.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt layer.pbtxt " "the consumers of x, ^x of layer too"
