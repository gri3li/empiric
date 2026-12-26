# empiric check prints nothing for a graph that TensorFlow accepts, and exits
# with 0, wherever in the mount it is called.
. "$(dirname "$0")/lib/lib.sh"
for graph in mul loop loop-many scopes square tables variables queue iterators summary; do
    start "tests/data/$graph.pbtxt"
    out=$("$EMPIRIC" check "$VFS") || fail "$graph: $out"
    expect "$out" "" "the check of $graph"
    stop
done
start
cd "$VFS/nodes"
expect "$("$EMPIRIC" check)" "" "the check in nodes/"
expect "$("$EMPIRIC" check y.pbtxt)" "" "the check by a node"
cd "$ROOT"
expect_error "not in a mount of empiricd" "$EMPIRIC" check "$WORK"
expect_error "no such file or directory" "$EMPIRIC" check "$VFS/nope"
