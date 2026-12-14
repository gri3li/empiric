# The root has functions/, graph.pbtxt, nodes/ and resources/.
. "$(dirname "$0")/lib.sh"
start
expect "$(names "$VFS")" "functions graph.pbtxt nodes resources" "the root"
