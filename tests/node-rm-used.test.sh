# empiric node rm of an input of other nodes names their files, says how to
# go on, and removes nothing.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"/nodes
expect_error "x.pbtxt: an input of other nodes, which stay:
  y.pbtxt
hint: --recursive removes them too" "$EMPIRIC" node rm x.pbtxt
[ -e x.pbtxt ] || fail "x is gone"
