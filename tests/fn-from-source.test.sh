# empiric fn mk --from changes the graph file at once: the call is in the place of
# the scope, a node that stays keeps its time, a new one has that of now, and a
# change of the file by another program is not lost; the run gives what it gave. A refused one leaves the
# file as it is.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
cd "$VFS"
expect_ok touch -d '2020-01-01' nodes/x.pbtxt nodes/layer/mul.pbtxt
echo 'node { name: "other" op: "NoOp" }' >>"$GRAPH"
expect_ok "$EMPIRIC" fn mk library/Layer --from nodes/layer --call call
expect "$(sed -n 's/^  name: "\(.*\)"$/\1/p' "$GRAPH" | tr '\n' ' ')" "x call layer other " "the nodes of the file, in order"
expect "$(stat -c %Y nodes/x.pbtxt)" "$(date -d '2020-01-01' +%s)" "the mtime of x"
[ "$(stat -c %Y library/Layer/nodes/mul.pbtxt)" -gt "$(date -d '2021-01-01' +%s)" ] ||
    fail "the node of the body has the time of the one it was made of"
expect_ok "$EMPIRIC" check
expect "$("$EMPIRIC" node run nodes/layer.pbtxt --input x=3)" "9" "3 * x of the function"
cp "$GRAPH" "$WORK/before"
expect_error "the function exists" "$EMPIRIC" fn mk library/Layer --from nodes/layer
expect_error "no node of nope" "$EMPIRIC" fn mk library/Other --from nodes/nope
cmp -s "$GRAPH" "$WORK/before" || fail "a refused fn mk changed the file"
cd /
