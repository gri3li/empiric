# An iterator with a shared_name is in resources/, but not read: that would
# move it.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/iterators.pbtxt
expect "$(names "$VFS/resources")" "it" "resources/"
on_server it/make
expect_error "Operation not permitted" cat "$VFS/resources/it"
