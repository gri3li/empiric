# With --dry-run what does not fit between a node or a function and others is a
# note, and the text is printed: an input that is not there, a type, a shape,
# and what takes the node. What is wrong in the node itself is an error.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
# noted <note> <command...>: goes well, prints a text and says <note>.
noted() {
    note=$1
    shift
    "$@" >"$WORK/out" 2>"$WORK/err" || fail "$*: $(cat "$WORK/err")"
    [ -s "$WORK/out" ] || fail "$*: no text"
    expect "$(cat "$WORK/err")" "empiric note: $note" "$*"
}
noted "k: no node nope" "$EMPIRIC" node mk --dry-run nodes/k.pbtxt Neg --input nope
noted "nodes/y.pbtxt: takes w as double, it is float
nodes/z.pbtxt: takes y as float, it is double
nodes/wrong_function.pbtxt: takes x as float, it is double" \
    "$EMPIRIC" node ch --dry-run nodes/x.pbtxt --attr dtype=double
noted "nodes/z.pbtxt: NodeDef expected inputs '' do not match 1 inputs specified
library/Outer/nodes/call.pbtxt: no node a" "$EMPIRIC" fn ch --dry-run Outer --rm-input a
expect_error "k: Neg takes 1 inputs, the node has 2" \
    "$EMPIRIC" node mk --dry-run nodes/k.pbtxt Neg --input x --input w
cd "$ROOT"
stop
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/a.pbtxt Placeholder --attr dtype=float --attr 'shape=[2 3]'
"$EMPIRIC" node mk --dry-run nodes/m.pbtxt MatMul --input a --input a >"$WORK/out" 2>"$WORK/err" ||
    fail "m: $(cat "$WORK/err")"
grep -q "empiric note: m: Dimensions must be equal" "$WORK/err" || fail "no note of m: $(cat "$WORK/err")"
# empiricd still refuses these: without --dry-run it is an error, and no file.
expect_error "m: Dimensions must be equal" "$EMPIRIC" node mk nodes/m.pbtxt MatMul --input a --input a
[ ! -e nodes/m.pbtxt ] || fail "a refused node has a file"
