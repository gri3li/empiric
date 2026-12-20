# empiric mount up of a graph that empiricd cannot read prints what empiricd
# said, exits 1, and mounts nothing.
. "$(dirname "$0")/lib/lib.sh"
mkdir -p "$VFS"
expect_error "No such file or directory" \
    "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/nope.pbtxt" "$VFS" --listen "127.0.0.1:$PORT"
case $out in
*"empiricd did not start, exit code 1"*) ;;
*) fail "mount up says '$out'" ;;
esac
mountpoint -q "$VFS" && fail "mounted"
true
