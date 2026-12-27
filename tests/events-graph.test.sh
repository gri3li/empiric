# empiricd writes the graph for TensorBoard to <graph>.events/graph/ at the load and
# after each save; a touch, which does not change the graph, writes nothing.
. "$(dirname "$0")/lib/lib.sh"
start
events() {
    find "$WORK/graph.events/graph" -name 'events.out.tfevents.*'
}
[ "$(events | wc -l)" = 1 ] || fail "no file of events at the load: $(ls -R "$WORK/graph.events" 2>&1)"
file=$(events)
grep -qa Placeholder "$file" || fail "no graph in the events at the load"
expect_ok "$EMPIRIC" node mk "$VFS/nodes/zebra.pbtxt" Neg --input y
grep -qa zebra "$file" || fail "no new node in the events after a save"
size=$(stat -c %s "$file")
touch "$VFS/nodes/zebra.pbtxt"
expect "$(stat -c %s "$file")" "$size" "the size of the events after a touch"
