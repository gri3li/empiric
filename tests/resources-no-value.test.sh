# A variable with no value on the server gives ENODATA.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
expect_error "No data available" cat "$VFS/resources/w"
