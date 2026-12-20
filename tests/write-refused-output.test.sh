# An input with a bad number of its output, such as x:abc, gives EINVAL.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Invalid argument" put "$VFS/nodes/e.pbtxt" 'op: "Identity" input: "x:abc"'
expect_log "a bad input x:abc"
