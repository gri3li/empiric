# The root has .empiric/, graph.pbtxt, library/, nodes/ and resources/.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(names "$VFS")" ".empiric graph.pbtxt library nodes resources" "the root"
