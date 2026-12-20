# A HashTableV2 that was never initialized gives ENODATA.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/tables.pbtxt
expect_error "No data available" cat "$VFS/resources/vocab"
