# touch sets the mtime of a node and its ctime to now, kept after a restart;
# mv keeps the mtime.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok touch -d '2020-01-02 03:04:05 UTC' nodes/y.pbtxt
expect "$(stat -c %Y nodes/y.pbtxt)" "1577934245" "the mtime of y"
[ "$(stat -c %Z nodes/y.pbtxt)" -gt 1577934245 ] || fail "the ctime of y is not now"
expect_ok mv nodes/y.pbtxt nodes/v.pbtxt
expect "$(stat -c %Y nodes/v.pbtxt)" "1577934245" "the mtime of v, once y"
cd "$WORK"
stop
cp "$GRAPH" "$WORK/saved.pbtxt"
start "$WORK/saved.pbtxt"
expect "$(stat -c %Y "$VFS/nodes/v.pbtxt")" "1577934245" "the mtime of v after a restart"
