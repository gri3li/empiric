# A file open for reading keeps the text it had at open(): a change of the
# graph while it is read is not in it, and the next open has the change.
. "$(dirname "$0")/lib/lib.sh"
start
cp "$VFS/.empiric/graph.pb" "$WORK/before"
python3 - "$VFS" >"$WORK/snapshot" 2>"$WORK/err" <<'PY' || fail "the read: $(cat "$WORK/err")"
import os, sys
root = sys.argv[1]
fd = os.open(os.path.join(root, ".empiric", "graph.pb"), os.O_RDONLY)
text = os.read(fd, 10)
os.remove(os.path.join(root, "nodes", "y.pbtxt"))
while piece := os.read(fd, 10):
    text += piece
os.close(fd)
sys.stdout.buffer.write(text)
PY
cmp "$WORK/snapshot" "$WORK/before" || fail "graph.pb read across a change is not as it was"
cmp -s "$VFS/.empiric/graph.pb" "$WORK/before" && fail "the next open has no change"
true
