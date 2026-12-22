# A node of a dataset that names a function of the library in an attribute,
# such as the f of a MapDataset: made with the short forms f=Double and
# output_shapes=[[]], it runs through an iterator, and the commands of fn see
# it as a call: fn ls counts it, fn show lists it, fn rm refuses, fn mv renames
# its f. A function that is not there is refused, by node mk and by a write,
# though TensorFlow would find it only in a run.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/iterators.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" fn mk Double --input x:int64 --output y:int64 --ret y=x
expect_ok "$EMPIRIC" node mk library/Double/nodes/s.pbtxt AddN --input x --input x
expect_ok "$EMPIRIC" fn ch Double --ret y=s

expect_error "bad: f: no function Nope; empiric fn mk makes it" \
    "$EMPIRIC" node mk nodes/bad.pbtxt MapDataset --input range --attr f=Nope --attr 'output_types=[int64]' \
    --attr 'output_shapes=[[]]'
expect_ok "$EMPIRIC" node mk nodes/map.pbtxt MapDataset --input range --attr f=Double \
    --attr 'output_types=[int64]' --attr 'output_shapes=[[]]'
grep -q 'attr { key: "f" value { func { name: "Double" } } }' nodes/map.pbtxt || fail "no f: $(cat nodes/map.pbtxt)"
grep -q 'attr { key: "output_shapes" value { list { shape { } } } }' nodes/map.pbtxt ||
    fail "no output_shapes: $(cat nodes/map.pbtxt)"

out=$("$EMPIRIC" node mk --dry-run nodes/m2.pbtxt MapDataset --input range --attr f=Double \
    --attr 'output_types=[int64]' --attr 'output_shapes=[[? 2] ?]')
echo "$out" | grep -qx '        shape { dim { size: -1 } dim { size: 2 } }' || fail "no shape [? 2]: $out"
echo "$out" | grep -qx '        shape { unknown_rank: true }' || fail "no shape ?: $out"

expect_ok "$EMPIRIC" node ch nodes/it/make.pbtxt --input 0=map
expect_ok "$EMPIRIC" node run nodes/it/make.pbtxt
expect "$("$EMPIRIC" node run nodes/it/next.pbtxt)" "0" "the first element, doubled"
expect "$("$EMPIRIC" node run nodes/it/next.pbtxt)" "2" "the second element, doubled"

expect "$("$EMPIRIC" fn ls | cut -f1,3)" "$(printf 'Double\t1')" "fn ls counts the dataset"
"$EMPIRIC" fn show Double | grep -qx '  nodes/map.pbtxt' || fail "fn show lists no call: $("$EMPIRIC" fn show Double)"
expect_error "called by nodes, which stay" "$EMPIRIC" fn rm Double
expect_ok "$EMPIRIC" fn mv Double Twice
grep -q 'func { name: "Twice" }' nodes/map.pbtxt || fail "fn mv left the f: $(grep 'key: "f"' nodes/map.pbtxt)"

sed 's/name: "Twice"/name: "Nope"/' nodes/map.pbtxt >"$WORK/map"
cp "$WORK/map" nodes/map.pbtxt 2>/dev/null && fail "a write of an f of no function went through"
expect_log "map: f: no function Nope"
cd /
