# empiric node show refuses a node that is not in the graph, and a file out
# of a mount, with exit code 1.
. "$(dirname "$0")/lib.sh"
start
expect_error "no such node in the graph" "$EMPIRIC" node show "$VFS/nodes/nope.pbtxt"
code=0
"$EMPIRIC" node show "$VFS/nodes/nope.pbtxt" 2>/dev/null || code=$?
expect "$code" "1" "the exit code of a missing node"
code=0
"$EMPIRIC" node show test/data/mul.pbtxt 2>/dev/null || code=$?
expect "$code" "1" "the exit code of a file out of a mount"
