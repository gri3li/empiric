# empiric mount up passes each --op-library to empiricd, a relative path from
# its own directory.
. "$(dirname "$0")/lib/lib.sh"
build_op_library "$WORK/times_two.so"
cp tests/data/custom.pbtxt "$WORK/custom.pbtxt"
mkdir "$VFS"
(cd "$WORK" && "$EMPIRIC" mount up --listen "127.0.0.1:$PORT" --op-library times_two.so custom.pbtxt "$VFS" >/dev/null) ||
    fail "mount up"
library=$(cat "$VFS/.empiric/ops/times_two/.library")
"$EMPIRIC" mount down "$VFS" >/dev/null || fail "mount down"
expect "$library" "$WORK/times_two.so" "the library of the mount"
