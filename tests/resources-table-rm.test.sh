# rm of a table destroys it: a client finds it empty and may fill it again.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/tables.pbtxt
on_server vocab/init
expect_ok rm "$VFS/resources/vocab"
expect_error "No data available" cat "$VFS/resources/vocab"
on_server vocab/init
expect "$(wc -l <"$VFS/resources/vocab" | tr -d ' ')" "2" "the lines of vocab"
