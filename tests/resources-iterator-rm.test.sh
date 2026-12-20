# rm of an iterator destroys it: a client must make it again.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/iterators.pbtxt
on_server it/make
on_server it/next
expect_ok rm "$VFS/resources/it"
if (on_server it/next) >/dev/null 2>&1; then
    fail "it/next after rm: no error"
fi
on_server it/make
on_server it/next
