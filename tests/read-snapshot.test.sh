# A file open for reading keeps the text it had at open(): a change of the
# graph while it is read is not in it, and the next open has the change.
. "$(dirname "$0")/lib/lib.sh"
start
before=$(cat "$VFS/graph.pbtxt")
python3 - "$VFS" >"$WORK/snapshot.txt" 2>&1 <<'PY' || fail "the read: $(cat "$WORK/snapshot.txt")"
import os, sys
root = sys.argv[1]
fd = os.open(os.path.join(root, "graph.pbtxt"), os.O_RDONLY)
text = os.read(fd, 10)
os.remove(os.path.join(root, "nodes", "y.pbtxt"))
while piece := os.read(fd, 10):
    text += piece
os.close(fd)
sys.stdout.write(text.decode())
PY
expect "$(cat "$WORK/snapshot.txt")" "$before" "graph.pbtxt read across a change"
expect "$(grep -c '^node {' "$VFS/graph.pbtxt")" "2" "the nodes after the change"
