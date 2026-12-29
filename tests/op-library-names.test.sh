# A library of custom ops is a directory of .empiric/ops/ by the name of its
# file, so two of one name, or one named tensorflow, stop empiricd before it
# mounts anything; the same file twice is one library.
. "$(dirname "$0")/lib/lib.sh"
mkdir "$WORK/a" "$WORK/b" "$VFS"
build_op_library "$WORK/a/ops.so"
cp "$WORK/a/ops.so" "$WORK/b/ops.so"
cp "$WORK/a/ops.so" "$WORK/tensorflow.so"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
expect_error "--op-library: $WORK/b/ops.so: the name ops is of $WORK/a/ops.so in .empiric/ops/" \
    "$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" \
    --op-library "$WORK/a/ops.so" --op-library "$WORK/b/ops.so"
expect_error "--op-library: $WORK/tensorflow.so: the name tensorflow is of the ops of TensorFlow" \
    "$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" --op-library "$WORK/tensorflow.so"
! mountpoint -q "$VFS" || fail "mounted"
start tests/data/custom.pbtxt --op-library "$WORK/a/ops.so" --op-library "$WORK/a/../a/ops.so"
expect "$(names "$VFS/.empiric/ops")" "ops tensorflow" "the libraries"
