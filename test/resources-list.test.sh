# resources/ has the variables that the graph declares, in their scopes.
. "$(dirname "$0")/lib.sh"
start test/data/variables.pbtxt
expect "$(names "$VFS/resources")" "dense v w" "resources/"
expect "$(names "$VFS/resources/dense")" "kernel" "resources/dense/"
