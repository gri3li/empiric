# A node is a file <name>.pbtxt in nodes/.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(names "$VFS/nodes")" "w.pbtxt x.pbtxt y.pbtxt" "nodes/"
