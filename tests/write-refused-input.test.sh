# An input of no node gives EINVAL.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'op: "Identity" input: "nope"'
expect_log "no node nope"
