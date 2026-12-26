# definition::Completer fills in what the inputs of a node tell: each graph of
# tests/data/ without those attributes gets the same ones back, whatever the
# order of its nodes, in loops and in the bodies of functions too.
. "$(dirname "$0")/lib/lib.sh"
build_program "$WORK/definition" tests/data/definition.cc
[ $# -gt 0 ] || set -- tests/data/*.pbtxt
cuts=0
for graph in "$@"; do
    # Not those of an op that TensorFlow has not got.
    "$WORK/definition" import "$graph" 2>/dev/null || continue
    # As it is, in the same layout; a cut of nothing.
    "$WORK/definition" complete "$graph" >"$WORK/whole"
    "$WORK/definition" cut "$graph" >"$WORK/cut"
    "$WORK/definition" complete "$WORK/cut" >"$WORK/completed"
    diff "$WORK/whole" "$WORK/completed" >"$WORK/diff" || fail "$graph: $(head -n 20 "$WORK/diff")"
    cmp -s "$WORK/whole" "$WORK/cut" || cuts=$((cuts + 1))
done
[ "$cuts" -gt 0 ] || fail "no graph had an attribute to fill in"
