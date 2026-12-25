# A file cannot be made where there is no place for it: outside of nodes/ and of
# the bodies, where a file that is not a node is a draft.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Operation not permitted" touch "$VFS/notes.txt"
expect_error "Operation not permitted" touch "$VFS/library/notes.txt"
