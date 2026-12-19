# empiric board up passes its options to TensorBoard, as TensorBoard reads
# them in /data/environment: --samples (samples_per_plugin), --purge
# (purge_orphaned_data), --reload (reload_interval) and --title
# (window_title). Without them, the defaults of TensorBoard, but the title:
# the file of the graph.
. "$(dirname "$0")/lib.sh"
start
board=$((PORT + 3100))
trap '"$EMPIRIC" board down "$GRAPH" >/dev/null 2>&1 || true; cleanup' EXIT
flags() {
    curl -s "http://localhost:$board/data/environment" | python3 -c '
import json, sys
f = json.load(sys.stdin)["debug"]["flags"]
print(json.dumps(f["samples_per_plugin"], sort_keys=True), f["purge_orphaned_data"], f["reload_interval"], f["window_title"])'
}
expect_ok "$EMPIRIC" board up --listen ":$board" "$VFS"
expect "$(flags)" '{} True 5.0 graph.pbtxt' "the defaults"
expect_ok "$EMPIRIC" board down "$VFS"
expect_ok "$EMPIRIC" board up --listen ":$board" -s scalars=0 --samples images=5,histograms=7 \
    --purge false -r 0.5 -t attention "$VFS"
expect "$(flags)" '{"histograms": 7, "images": 5, "scalars": 0} False 0.5 attention' "the options given"
expect_ok "$EMPIRIC" board down "$VFS"
expect_error "scalars: not plugin=n" "$EMPIRIC" board up -s scalars "$VFS"
expect_error "scalars=x: not plugin=n" "$EMPIRIC" board up -s scalars=x "$VFS"
expect_error "--reload" "$EMPIRIC" board up -r -1 "$VFS"
expect_error "--purge" "$EMPIRIC" board up --purge maybe "$VFS"
