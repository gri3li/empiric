# A client loads libraries only of a mount of empiricd: a directory that merely
# has .empiric/op-libraries loads nothing, as that would run its code.
. "$(dirname "$0")/lib/lib.sh"
mkdir -p "$WORK/copy/.empiric" "$WORK/copy/nodes"
cp tests/data/mul.pbtxt "$WORK/copy/graph.pbtxt"
: >"$WORK/copy/nodes/y.pbtxt"
# A load of it would fail and say so.
echo "$WORK/none.so" >"$WORK/copy/.empiric/op-libraries"
expect_ok "$EMPIRIC" node show "$WORK/copy/nodes/y.pbtxt"
