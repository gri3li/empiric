# empiric board inspect prints the tags of the events of a graph, from their
# files, a line each: all the points, the steps apart, the least and the
# greatest step, the last, least and greatest value of a scalar, NaN left out
# of these two, and the points whose step goes back. --field gives the values only,
# --run and --tag keep those.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/summary.pbtxt
cd "$VFS"
"$EMPIRIC" node run nodes/create.pbtxt --input "logdir=$WORK/graph.events/train" >/dev/null || fail "create"
for point in 0=1.5 1=nan 2=0.25 2=0.75 1=3; do
    "$EMPIRIC" node run nodes/write.pbtxt --input "step=${point%=*}" --input "value=${point#*=}" >/dev/null ||
        fail "write $point"
done
"$EMPIRIC" node run nodes/flush.pbtxt >/dev/null || fail "flush"
expect "$("$EMPIRIC" board inspect --run train "$VFS")" \
    "run    tag   kind     points  steps  from  to  last  min   max  disorder
train  loss  scalars  5       3      0     2   3     0.25  3    1" "the table of train"
expect "$("$EMPIRIC" board inspect --field run,tag,kind "$VFS")" "$(printf 'graph\t-\tgraph\ntrain\tloss\tscalars')" \
    "a line per tag, the graph of the mount first"
expect "$("$EMPIRIC" board inspect --field last --tag loss "$GRAPH")" "3" "by the source"
# With --color, the header, labels, as it is, each value painted, a disorder
# red, - faint; once the colors are cut, the same columns. -o: never
# painted.
esc=$(printf '\033')
p() {
    printf '%s[%sm%s%s[0m' "$esc" "$1" "$2" "$esc"
}
expect "$("$EMPIRIC" board inspect --color --run train "$VFS")" \
    "run    tag   kind     points  steps  from  to  last  min   max  disorder
$(p 94 train)  $(p 94 loss)  $(p 94 scalars)  $(p 94 5)       $(p 94 3)      $(p 94 0)     $(p 94 2)   $(p 94 3)     $(p 94 0.25)  $(p 94 3)    $(p '1;31' 1)" \
    "the table painted"
expect "$("$EMPIRIC" board inspect --color "$VFS" | sed -n 2p | sed "s/$esc\[[0-9;]*m//g")" \
    "$("$EMPIRIC" board inspect "$VFS" | sed -n 2p)" "the same columns without the colors"
"$EMPIRIC" board inspect --color --run graph "$VFS" | sed -n 2p | grep -Fq "$(p 2 -)" ||
    fail "no - faint"
case $("$EMPIRIC" board inspect --color --field run,disorder "$VFS") in
*"$esc"*) fail "-o painted" ;;
esac
expect_error "no tag of --run and --tag" "$EMPIRIC" board inspect --tag nope "$VFS"
expect_error "nope not in" "$EMPIRIC" board inspect --field nope "$VFS"
cp "$ROOT/tests/data/mul.pbtxt" "$WORK/other.pbtxt"
expect_error "other.events: no events" "$EMPIRIC" board inspect "$WORK/other.pbtxt"
cd /workspace
