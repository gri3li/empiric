# nodes/tmp/ is the scope of the temporary nodes: always there, though no node
# keeps it, and it cannot be made, removed or moved. Its nodes run as any,
# live as long as the mount and are never saved: a change of them alone writes
# no file. A temporary node takes any node; a node out of tmp/ takes none, so
# a node goes out of tmp/ by mv, and into it only when no node out of it takes
# it.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
[ -d nodes/tmp ] || fail "no nodes/tmp"
expect "$(names nodes/tmp)" "" "nodes/tmp/ with no node"
saved=$(stat -c %y "$GRAPH")
expect_ok "$EMPIRIC" node mk nodes/tmp/a.pbtxt Const --attr dtype=float --attr value=2.5
expect "$("$EMPIRIC" node run nodes/tmp/a.pbtxt)" "2.5" "a temporary node runs"
grep -q 'name: "tmp/a"' graph.pbtxt || fail "no tmp/a in the graph of the mount"
if grep -q 'tmp/' "$GRAPH"; then
    fail "a temporary node in the saved graph: $(cat "$GRAPH")"
fi
expect "$(stat -c %y "$GRAPH")" "$saved" "a change of tmp/ alone saves nothing"
expect_ok "$EMPIRIC" node mk nodes/tmp/b.pbtxt Mul --input y --input tmp/a
expect "$("$EMPIRIC" node run nodes/tmp/b.pbtxt --input x=2)" "10" "a temporary node takes any"
expect_error "c takes tmp/a, a temporary node: a node out of tmp/ cannot take one" \
    "$EMPIRIC" node mk nodes/c.pbtxt Identity --input tmp/a
expect_error "Invalid argument" put nodes/c.pbtxt 'op: "Identity" input: "tmp/a"'
# Out of tmp/ by mv: saved now, and the temporary b takes it by its new name.
expect_ok mv nodes/tmp/a.pbtxt nodes/a.pbtxt
grep -q 'name: "a"' "$GRAPH" || fail "a not saved after mv out of tmp/"
expect "$(field nodes/tmp/b.pbtxt input)" "y a" "the inputs of tmp/b after the mv"
# Into tmp/: not while y, out of it, takes x.
expect_error "Device or resource busy" mv nodes/x.pbtxt nodes/tmp/x.pbtxt
[ -e nodes/x.pbtxt ] || fail "x gone after a refused mv"
expect_error "File exists" mkdir nodes/tmp
expect_error "Device or resource busy" rmdir nodes/tmp
expect_error "Device or resource busy" mv nodes/tmp nodes/other
expect_ok "$EMPIRIC" node rm nodes/tmp/b.pbtxt
[ -d nodes/tmp ] || fail "nodes/tmp gone with its last node"
# A mount anew has none of them.
expect_ok "$EMPIRIC" node mk nodes/tmp/d.pbtxt Const --attr dtype=float --attr value=1
cd /
cp "$GRAPH" "$WORK/saved.pbtxt"
stop
start "$WORK/saved.pbtxt"
expect "$(names "$VFS/nodes/tmp")" "" "nodes/tmp/ after a mount anew"
