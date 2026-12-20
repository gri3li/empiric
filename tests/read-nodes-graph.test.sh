# The node files together are a GraphDef: `cat nodes/*.pbtxt` is the text of
# a graph of these nodes.
. "$(dirname "$0")/lib/lib.sh"
start
cat "$VFS"/nodes/*.pbtxt >"$WORK/nodes.pbtxt"
python3 - "$WORK/nodes.pbtxt" >"$WORK/parse.log" 2>&1 <<'PY' || fail "not a GraphDef: $(cat "$WORK/parse.log")"
import sys
from google.protobuf import text_format
from tensorflow.core.framework import graph_pb2
graph = text_format.Parse(open(sys.argv[1]).read(), graph_pb2.GraphDef())
print(" ".join(sorted(node.name for node in graph.node)))
PY
expect "$(cat "$WORK/parse.log")" "w x y" "the nodes of the GraphDef"
