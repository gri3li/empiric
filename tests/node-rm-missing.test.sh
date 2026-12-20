# empiric node rm of no node says so and removes nothing.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "nodes/nope.pbtxt: no such node in the graph" "$EMPIRIC" node rm nodes/y.pbtxt nodes/nope.pbtxt
[ -e nodes/y.pbtxt ] || fail "y is gone"
