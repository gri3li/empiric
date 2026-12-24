# A library that cannot be loaded stops empiricd before it mounts anything.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir "$VFS"
expect_error "--op-library: $WORK/none.so: " \
    "$EMPIRICD" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" --op-library "$WORK/none.so"
! mountpoint -q "$VFS" || fail "mounted"
