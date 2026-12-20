# rmdir of a scope with nodes gives ENOTEMPTY.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
expect_error "Directory not empty" rmdir "$VFS/nodes/layer"
