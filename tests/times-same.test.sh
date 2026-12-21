# A node written again with the same text keeps its times.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt Identity --input y
before=$(stat -c '%Y %Z' nodes/z.pbtxt)
sleep 1.1
cp nodes/z.pbtxt "$WORK/z"
expect_ok cp "$WORK/z" nodes/z.pbtxt
expect "$(stat -c '%Y %Z' nodes/z.pbtxt)" "$before" "the times of z"
