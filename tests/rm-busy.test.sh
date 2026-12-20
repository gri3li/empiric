# rm of an input of another node gives EBUSY.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "Device or resource busy" rm "$VFS/nodes/w.pbtxt"
expect_log "w is an input of y"
