# empiric node feeds of many nodes prints each placeholder once, in the order
# of the graph.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/k.pbtxt Placeholder --attr dtype=float
expect_ok "$EMPIRIC" node mk nodes/u.pbtxt AddN -i k -i x
expect "$("$EMPIRIC" node feeds nodes/u.pbtxt nodes/y.pbtxt | tr '\n' ';')" "x float ?;k float ?;" "the feeds of u and y"
