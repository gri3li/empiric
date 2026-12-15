# empiric mount start mounts a graph in the background and returns once it is
# mounted: the table of mounts has the graph as the source, of the type
# fuse.empiricd, and the log is ~/.local/state/empiric/empiricd.log, its lines
# with the pid of empiricd.
. "$(dirname "$0")/lib.sh"
cp example/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
export HOME=$WORK
out=$("$EMPIRIC" mount start "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT") ||
    fail "mount start: $out"
mountpoint -q "$VFS" || fail "not mounted: $out"
expect "$(awk -v dir="$VFS" '$2 == dir { print $1, $3 }' /proc/mounts)" \
    "$WORK/graph.pbtxt fuse.empiricd" "the source and the type of the mount"
expect "$(sed -n 's/^  op: "\(.*\)"$/\1/p' "$VFS/nodes/y.pbtxt")" "Mul" "the op of y"
log=$HOME/.local/state/empiric/empiricd.log
pid=$(pgrep -f "empiricd $WORK/graph.pbtxt")
grep -q "\[$pid\] *INFO    EMPIRICD   mounted at $VFS" "$log" || fail "the log: $(cat "$log")"
case $out in
*"$WORK/graph.pbtxt at $VFS, grpc://127.0.0.1:$PORT, log $log") ;;
*) fail "mount start says '$out'" ;;
esac
