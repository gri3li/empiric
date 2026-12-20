# graph.pbtxt is the whole GraphDef.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(grep -c '^node {' "$VFS/graph.pbtxt")" "3" "the nodes in graph.pbtxt"
