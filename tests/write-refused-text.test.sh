# A text that is not a NodeDef gives EINVAL.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'not a node'
expect_log 'write /nodes/e.pbtxt: 1:5: Message type "tensorflow.NodeDef" has no field named "not"'
