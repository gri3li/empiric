# empiric board inspect prints the tags of the events of a graph, from their
# files, a line each: all the points, the steps apart, the least and the
# greatest step, the last, least and greatest value of a scalar, NaN left out
# of these two, and the points whose step goes back. -o gives the values only,
# --run and --tag keep those.
. "$(dirname "$0")/lib.sh"
start test/data/summary.pbtxt
cd "$VFS"
"$EMPIRIC" node run nodes/create.pbtxt -i "logdir=$WORK/graph.events/train" >/dev/null || fail "create"
for point in 0=1.5 1=nan 2=0.25 2=0.75 1=3; do
    "$EMPIRIC" node run nodes/write.pbtxt -i "step=${point%=*}" -i "value=${point#*=}" >/dev/null ||
        fail "write $point"
done
"$EMPIRIC" node run nodes/flush.pbtxt >/dev/null || fail "flush"
expect "$("$EMPIRIC" board inspect --run train "$VFS")" \
    "run    tag   kind     points  steps  from  to  last  min   max  disorder
train  loss  scalars  5       3      0     2   3     0.25  3    1" "the table of train"
expect "$("$EMPIRIC" board inspect -o run,tag,kind "$VFS")" "$(printf 'graph\t-\tgraph\ntrain\tloss\tscalars')" \
    "a line per tag, the graph of the mount first"
expect "$("$EMPIRIC" board inspect -o last --tag loss "$GRAPH")" "3" "by the source"
expect_error "no tag of --run and --tag" "$EMPIRIC" board inspect --tag nope "$VFS"
expect_error "nope not in" "$EMPIRIC" board inspect -o nope "$VFS"
cp "$ROOT/example/mul.pbtxt" "$WORK/other.pbtxt"
expect_error "other.events: no events" "$EMPIRIC" board inspect "$WORK/other.pbtxt"
cd /workspace
