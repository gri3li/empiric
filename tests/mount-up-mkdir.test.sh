# empiric mount up refuses a target that is missing, before empiricd starts,
# and says that --mkdir creates it; with --mkdir it creates the target, its
# parents too. A target that is a file is refused, --mkdir or not.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
expect_error "$WORK/new: no such directory; --mkdir creates it" \
    "$EMPIRIC" mount up --log-file "$WORK/log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$WORK/new"
[ -e "$WORK/new" ] && fail "the target was made without --mkdir"
[ -s "$WORK/log" ] && fail "empiricd started: $(cat "$WORK/log")"
expect_ok "$EMPIRIC" mount up --mkdir --log-file "$WORK/log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$WORK/new/vfs"
mountpoint -q "$WORK/new/vfs" || fail "not mounted at $WORK/new/vfs"
expect_ok "$EMPIRIC" mount down "$WORK/new/vfs"
expect_error "$WORK/graph.pbtxt: not a directory" \
    "$EMPIRIC" mount up --mkdir --log-file "$WORK/log" --listen "127.0.0.1:$PORT" "$WORK/graph.pbtxt" "$WORK/graph.pbtxt"
