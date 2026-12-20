# mkdir of a scope that is there gives EEXIST.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
expect_error "File exists" mkdir "$VFS/nodes/layer"
