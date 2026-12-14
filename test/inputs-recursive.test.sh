# empiric inputs -r gives the inputs of the inputs too, through scopes and
# control inputs.
. "$(dirname "$0")/lib.sh"
start test/data/scopes.pbtxt
cd "$VFS/nodes"
expect "$("$EMPIRIC" inputs -r layer.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt x.pbtxt layer/c.pbtxt " "the inputs of layer"
