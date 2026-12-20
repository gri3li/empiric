# A node written into a scope that mkdir made removes the NoOp .keep of the
# scopes above it: the node keeps them. A .keep written by mkdir removes none,
# so mkdir -p keeps every scope it made.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok mkdir -p "$VFS/nodes/a/b"
expect "$(names "$VFS/nodes/a")" ".keep.pbtxt b" "nodes/a/ after mkdir -p"
expect "$(names "$VFS/nodes/a/b")" ".keep.pbtxt" "nodes/a/b/ after mkdir -p"
printf 'op: "Identity" input: "y"' > "$VFS/nodes/a/b/q.pbtxt" || fail "write q"
expect "$(names "$VFS/nodes/a")" "b" "nodes/a/ after the write"
expect "$(names "$VFS/nodes/a/b")" "q.pbtxt" "nodes/a/b/ after the write"
expect "$("$EMPIRIC" node run "$VFS/nodes/a/b/q.pbtxt" --input x=3)" "6" "q for x=3"
