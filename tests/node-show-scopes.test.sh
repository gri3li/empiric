# empiric node show goes through scopes and control inputs, each node once.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
cd "$VFS/nodes"
expect "$("$EMPIRIC" node show --recursive --inputs --field file layer.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt x.pbtxt layer/c.pbtxt " "the inputs of layer"
expect "$("$EMPIRIC" node show --consumers --field file layer/c.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt " "the consumers of layer/c"
expect "$("$EMPIRIC" node show --recursive --consumers --field file layer/c.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt layer.pbtxt " "all the consumers of layer/c"
expect "$("$EMPIRIC" node show --consumers --field file x.pbtxt | tr '\n' ' ')" \
    "layer/mul.pbtxt layer.pbtxt " "the consumers of x, ^x of layer too"
