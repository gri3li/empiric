# A binary graph keeps the comment of a node as its attribute, across a
# restart.
. "$(dirname "$0")/lib.sh"
python3 - "$WORK/mul.pb" >"$WORK/convert.log" 2>&1 <<'PY' || fail "the conversion: $(cat "$WORK/convert.log")"
import sys
from google.protobuf import text_format
from tensorflow.core.framework import graph_pb2
graph = text_format.Parse(open("example/mul.pbtxt").read(), graph_pb2.GraphDef())
open(sys.argv[1], "wb").write(graph.SerializeToString())
PY
start "$WORK/mul.pb"
printf '%s\n' '# y is x times w.' 'op: "Mul" input: "x" input: "w"' >"$WORK/y"
expect_ok cp "$WORK/y" "$VFS/nodes/y.pbtxt"
stop
"$EMPIRICD" --graph "$GRAPH" --mountpoint "$VFS" --port "$PORT" >"$LOG" 2>&1 &
PID=$!
while ! mountpoint -q "$VFS"; do sleep 0.05; done
expect "$(sed -n 2p "$VFS/nodes/y.pbtxt")" "# y is x times w." "the comment of y after a restart"
