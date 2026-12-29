# A client loads libraries only of a mount of empiricd: a directory that merely
# has .empiric/ops/ loads nothing, as that would run its code.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/copy/.empiric/ops/none" "$WORK/copy/nodes"
cp "$VFS/.empiric/graph.pb" "$WORK/copy/.empiric/graph.pb"
: >"$WORK/copy/nodes/y.pbtxt"
# A load of it would fail and say so.
echo "$WORK/none.so" >"$WORK/copy/.empiric/ops/none/.library"
expect_ok "$EMPIRIC" node show "$WORK/copy/nodes/y.pbtxt"
