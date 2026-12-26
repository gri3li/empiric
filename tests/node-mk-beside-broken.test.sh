# empiric node mk and ch check only the node, what it needs and what takes it:
# what is broken elsewhere in the graph does not matter, in the graph and in a
# body. The graph is read-only, as TensorFlow refuses it, so with --dry-run.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
# quiet <command...>: goes well and says nothing on stderr.
quiet() {
    "$@" >"$WORK/out" 2>"$WORK/err" || fail "$*: $(cat "$WORK/err")"
    [ ! -s "$WORK/err" ] || fail "$*: $(cat "$WORK/err")"
}
quiet "$EMPIRIC" node mk --dry-run nodes/k.pbtxt Neg --input y
expect "$(field "$WORK/out" input)" "y" "the input of k"
grep -q 'key: "T" value { type: DT_FLOAT }' "$WORK/out" || fail "no T of k: $(cat "$WORK/out")"
quiet "$EMPIRIC" node mk --dry-run nodes/k.pbtxt Outer --input y
quiet "$EMPIRIC" node ch --dry-run nodes/w.pbtxt --attr value=5
quiet "$EMPIRIC" node ch --dry-run nodes/y.pbtxt --input 1=x
quiet "$EMPIRIC" node mk --dry-run library/Outer/nodes/k.pbtxt Neg --input call
quiet "$EMPIRIC" node mk --dry-run library/Broken/nodes/k.pbtxt Neg --input a
quiet "$EMPIRIC" fn mk --dry-run Same --input x:float --output y:float --ret y=x
quiet "$EMPIRIC" fn ch --dry-run Outer --output c:float --ret c=a
