# A node is written as it reads, `node { ... }`, or as the fields of a NodeDef
# alone; a text with two nodes is refused.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'node { op: "AddV2" input: "x" input: "w" }'
expect "$(field "$VFS/nodes/z.pbtxt" op)" "AddV2" "the op of z"
expect_error "Invalid argument" put "$VFS/nodes/q.pbtxt" 'node { op: "NoOp" } node { op: "NoOp" }'
expect_log "a node file has one node and nothing else"
