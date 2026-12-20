# rmdir of a scope with only its .keep removes it.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok mkdir "$VFS/nodes/layer"
expect_ok rmdir "$VFS/nodes/layer"
[ ! -e "$VFS/nodes/layer" ] || fail "layer/ is there"
