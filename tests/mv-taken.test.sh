# mv of a node to a taken name gives EEXIST: nothing is replaced.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "File exists" mv "$VFS/nodes/x.pbtxt" "$VFS/nodes/w.pbtxt"
