# A file that is not a .pbtxt cannot be made: the graph has no place for it.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Operation not permitted" touch "$VFS/nodes/notes.txt"
