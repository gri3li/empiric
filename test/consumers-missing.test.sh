# empiric node consumers refuses a node that is not in the graph, with exit
# code 1.
. "$(dirname "$0")/lib.sh"
start
expect_error "no such node" "$EMPIRIC" node consumers "$VFS/nodes/nope.pbtxt"
code=0
"$EMPIRIC" node consumers "$VFS/nodes/nope.pbtxt" 2>/dev/null || code=$?
expect "$code" "1" "the exit code"
