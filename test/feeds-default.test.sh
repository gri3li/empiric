# empiric node feeds goes through control inputs, and leaves out a
# PlaceholderWithDefault, which needs no value.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/p.pbtxt Placeholder --attr dtype=int32
expect_ok "$EMPIRIC" node mk nodes/d.pbtxt PlaceholderWithDefault -i w --attr dtype=float --attr 'shape=[]'
expect_ok "$EMPIRIC" node mk nodes/q.pbtxt AddN -i y -i d -i ^p
expect "$("$EMPIRIC" node feeds nodes/q.pbtxt | tr '\n' ';')" "x float ?;p int32 ?;" "the feeds of q"
