# empiric node rm removes a node that no other takes.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node rm nodes/y.pbtxt
[ ! -e nodes/y.pbtxt ] || fail "y is there"
grep -q 'name: "y"' "$GRAPH" && fail "y is in the saved graph"
true
