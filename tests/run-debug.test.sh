# empiric node run --debug writes the dumps of Debugger V2 to the root of the
# logdir, which TensorBoard reads as one run: the graph and a trace of each
# tensor, NaN as NaN; the graph file stays as it is. A second run, after a
# restart of empiricd, goes to the same run, and is on the disk within a
# second, while empiricd still runs.
. "$(dirname "$0")/lib/lib.sh"

start
before=$(cat "$GRAPH")
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=nan --debug)" "nan" "the value of y"
expect "$(cat "$GRAPH")" "$before" "the graph file after --debug"
stop
# The server names its files by the second: a second empiricd in the same
# second would write over those of the first.
second=$(date +%s)
while [ "$(date +%s)" = "$second" ]; do sleep 0.05; done
"$EMPIRICD" "$GRAPH" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1 &
PID=$!
while ! mountpoint -q "$VFS"; do sleep 0.05; done
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 --debug=shape)" "6" "the value of y"
sleep 1.5

python3 - "$WORK/graph.events" <<'EOF' >"$WORK/read" 2>&1 || fail "the dumps: $(cat "$WORK/read")"
import sys
from tensorflow.python.debug.lib import debug_events_reader
with debug_events_reader.DebugDataReader(sys.argv[1]) as reader:
    reader.update()
    traces = reader.graph_execution_traces()
    print(len(reader.outermost_graphs()), "graphs")
    for trace in traces:
        print(trace.op_name, trace.output_slot, trace.tensor_debug_mode)
    nan = [t for t in traces if t.tensor_debug_mode == 4 and t.op_name == "y"]
    print("y nan", int(reader.graph_execution_trace_to_tensor_value(nan[0])[4]))
EOF
expect "$(grep -v '^[0-9a-zA-Z]* [0-9] [0-9]$' "$WORK/read" | grep -v WARNING)" "2 graphs
y nan 1" "the run of the dumps"
expect "$(grep -c '^[xwy] 0 4$' "$WORK/read")" "3" "the traces of full-health"
expect "$(grep -c '^[xwy] 0 5$' "$WORK/read")" "3" "the traces of shape"
