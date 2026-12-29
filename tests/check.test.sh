# empiric check prints nothing for a graph that TensorFlow accepts, and exits
# with 0; what is wrong it prints, and exits with 1.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS/nodes"
expect "$("$EMPIRIC" check)" "" "the check in nodes/"
expect_ok "$EMPIRIC" node rm --recursive x.pbtxt
expect_ok put y.pbtxt 'op: "Neg" input: "x"'
code=0
out=$("$EMPIRIC" check) || code=$?
expect "$code: $out" "1: y.pbtxt: no node x" "the check of a broken graph"
cd "$ROOT"
