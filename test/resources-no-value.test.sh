# A variable with no value on the server gives ENODATA.
. "$(dirname "$0")/lib.sh"
start test/data/variables.pbtxt
expect_error "No data available" cat "$VFS/resources/w"
