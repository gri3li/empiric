# --op-library of empiricd loads custom ops: a graph with them mounts writable,
# .empiric/ops/ has a directory of the library with its ops and its path, and
# empiric, which loads it from there, makes, shows and runs a node of its op.
. "$(dirname "$0")/lib/lib.sh"
build_op_library "$WORK/times_two.so"
start tests/data/custom.pbtxt --op-library "$WORK/times_two.so"
ops=$VFS/.empiric/ops
expect "$(names "$ops")" "tensorflow times_two" "the libraries of the mount"
expect "$(names "$ops/times_two")" ".library EmpiricTestTimesTwo" "the library"
expect "$(cat "$ops/times_two/.library")" "$WORK/times_two.so" "the path of the library"
expect "$(cat "$ops/times_two/EmpiricTestTimesTwo")" \
    "$("$EMPIRIC" op show --op-library "$WORK/times_two.so" EmpiricTestTimesTwo)" "the file of its op"
[ ! -e "$ops/tensorflow/EmpiricTestTimesTwo" ] || fail "its op is of TensorFlow too"
expect_ok "$EMPIRIC" node mk "$VFS/nodes/u.pbtxt" EmpiricTestTimesTwo --input t
expect "$(field "$VFS/nodes/u.pbtxt" op)" "EmpiricTestTimesTwo" "the op of the new node"
expect_ok "$EMPIRIC" node show "$VFS/nodes/u.pbtxt"
out=$("$EMPIRIC" node run "$VFS/nodes/u.pbtxt" --input x=3 2>&1) || fail "node run: $out"
case $out in
*12*) ;;
*) fail "node run of 2 * 2 * 3: $out" ;;
esac
