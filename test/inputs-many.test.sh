# empiric node inputs takes several nodes, and prints each input once.
. "$(dirname "$0")/lib.sh"
start
expect "$("$EMPIRIC" node inputs "$VFS/nodes/y.pbtxt" "$VFS/nodes/y.pbtxt" | sed "s|^$VFS/||" | tr '\n' ' ')" \
    "nodes/x.pbtxt nodes/w.pbtxt " "the inputs of y, twice"
