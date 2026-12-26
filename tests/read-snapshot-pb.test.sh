# .empiric/graph.pb is the whole graph in the binary format, for programs: the
# same as the nodes and functions show, without their times, as it is now; it
# cannot be written.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
expect_ok "$EMPIRIC" node mk "$VFS/nodes/n.pbtxt" Neg --input y --comment 'Минус y.'
expect_ok "$EMPIRIC" node mk "$VFS/library/SquareOf/nodes/m.pbtxt" Neg --input x
python3 - "$VFS" >"$WORK/out" 2>"$WORK/err" <<'PY' || fail "$(tail -n 5 "$WORK/err")"
import sys
from tensorflow.core.framework import graph_pb2
graph = graph_pb2.GraphDef()
graph.ParseFromString(open(sys.argv[1] + "/.empiric/graph.pb", "rb").read())
body = graph.library.function[0].node_def
print(*(node.name for node in graph.node), "|", *(node.name for node in body))
print(graph.node[2].attr["_comment"].s.decode())
nodes = [*graph.node, *body]
print("times", sum(name in node.attr for node in nodes for name in ("_btime", "_mtime", "_ctime")))
PY
expect "$(cat "$WORK/out")" "x y n | mul m
Минус y.
times 0" "graph.pb"
expect_error "Read-only file system" cp "$WORK/out" "$VFS/.empiric/graph.pb"
