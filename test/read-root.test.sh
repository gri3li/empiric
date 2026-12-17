# The root has .empiric/, functions/, graph.pbtxt, nodes/ and resources/.
. "$(dirname "$0")/lib.sh"
start
expect "$(names "$VFS")" ".empiric functions graph.pbtxt nodes resources" "the root"
