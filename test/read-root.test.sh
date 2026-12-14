# The root has functions/, graph.pbtxt, nodes/, resources/ and server.
. "$(dirname "$0")/lib.sh"
start
expect "$(names "$VFS")" "functions graph.pbtxt nodes resources server" "the root"
