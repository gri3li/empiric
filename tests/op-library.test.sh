# --op-library of empiricd loads custom ops: a graph with them mounts writable,
# .empiric/op-libraries lists the library, and empiric, which loads it from
# there, makes, shows and runs a node of its op.
. "$(dirname "$0")/lib/lib.sh"
build_op_library "$WORK/times_two.so"
start tests/data/custom.pbtxt --op-library "$WORK/times_two.so"
expect "$(cat "$VFS/.empiric/op-libraries")" "$WORK/times_two.so" "the libraries of the mount"
expect_ok "$EMPIRIC" node mk "$VFS/nodes/u.pbtxt" EmpiricTestTimesTwo --input t
expect "$(field "$VFS/nodes/u.pbtxt" op)" "EmpiricTestTimesTwo" "the op of the new node"
expect_ok "$EMPIRIC" node show "$VFS/nodes/u.pbtxt"
out=$("$EMPIRIC" node run "$VFS/nodes/u.pbtxt" --input x=3 2>&1) || fail "node run: $out"
case $out in
*12*) ;;
*) fail "node run of 2 * 2 * 3: $out" ;;
esac
