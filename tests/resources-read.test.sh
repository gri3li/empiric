# A resource reads as the value of its variable on the server.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
on_server w/assign dense/kernel/assign v/assign
expect "$(cat "$VFS/resources/w")" "[1 2]" "w"
expect "$(cat "$VFS/resources/dense/kernel")" "[[1 2]
 [3 4]]" "dense/kernel"
expect "$(cat "$VFS/resources/v")" "5" "v"
