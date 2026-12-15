# empiric node inputs --recursive gives the inputs of the inputs too, through scopes and
# control inputs.
. "$(dirname "$0")/lib.sh"
start test/data/scopes.pbtxt
cd "$VFS/nodes"
expect "$("$EMPIRIC" node inputs --recursive layer.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt x.pbtxt layer/c.pbtxt " "the inputs of layer"
