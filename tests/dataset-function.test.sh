# A node of a dataset that names a function of the library in an attribute,
# such as the f of a MapDataset: made with the short forms f=Double and
# output_shapes=[[]], it runs through an iterator, and the function has it as a
# caller: fn show counts and lists it, fn rm refuses, mv renames its f. A
# function that is not there is a note of node mk, and a problem of check,
# though TensorFlow would find it only in a run.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/iterators.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" fn mk library/Double --input x:int64 --output y:int64 --ret y=x
expect_ok "$EMPIRIC" node mk library/Double/nodes/s.pbtxt AddN --input x --input x
expect_ok "$EMPIRIC" fn ch library/Double --ret y=s

expect_note "bad: f: no function Nope; empiric fn mk makes it" \
    "$EMPIRIC" node mk --dry-run nodes/bad.pbtxt MapDataset --input range --attr f=Nope --attr 'output_types=[int64]' \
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

expect "$("$EMPIRIC" fn show --field name,callers library/*)" "$(printf 'Double\t1')" "fn show counts the dataset"
"$EMPIRIC" fn show library/Double | grep -qx '  nodes/map.pbtxt  MapDataset' || fail "fn show lists no call: $("$EMPIRIC" fn show library/Double)"
expect_error "called by nodes, which stay" "$EMPIRIC" fn rm library/Double
expect_ok mv library/Double library/Twice
grep -q 'func { name: "Twice" }' nodes/map.pbtxt || fail "mv left the f: $(grep 'key: "f"' nodes/map.pbtxt)"

sed 's/name: "Twice"/name: "Nope"/' nodes/map.pbtxt >"$WORK/map"
expect_ok cp "$WORK/map" nodes/map.pbtxt
expect_error "nodes/map.pbtxt: f: no function Nope" "$EMPIRIC" check
cd /
