# empiric mount up mounts a graph in the background and returns once it is
# mounted: the table of mounts has the graph as the source, of the type
# fuse.empiricd, and the log is <graph>.logs/empiricd.log next to the graph,
# its lines with the pid of empiricd. It prints the mount as mount show.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
out=$("$EMPIRIC" mount up "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT" --log-level info) ||
    fail "mount up: $out"
mountpoint -q "$VFS" || fail "not mounted: $out"
expect "$(awk -v dir="$VFS" '$2 == dir { print $1, $3 }' /proc/mounts)" \
    "$WORK/graph.pbtxt fuse.empiricd" "the source and the type of the mount"
expect "$(sed -n 's/^  op: "\(.*\)"$/\1/p' "$VFS/nodes/y.pbtxt")" "Mul" "the op of y"
log=$WORK/graph.logs/empiricd.log
pid=$(pgrep -f "empiricd $WORK/graph.pbtxt")
grep -q "\[$pid\] *INFO    EMPIRICD   mounted at $VFS" "$log" || fail "the log: $(cat "$log")"
expect "$out" "state   up
pid     $pid
listen  grpc://127.0.0.1:$PORT
graph   $WORK/graph.pbtxt
mount   $VFS
logdir  $WORK/graph.events
log     $log" "what mount up says"
