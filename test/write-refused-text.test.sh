# A text that is not a NodeDef gives EINVAL.
. "$(dirname "$0")/lib.sh"
start
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'not a node'
expect_log "not a NodeDef"
