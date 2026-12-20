# rm of a node removes it.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok rm "$VFS/nodes/y.pbtxt"
expect "$(names "$VFS/nodes")" "tmp w.pbtxt x.pbtxt" "nodes/"
