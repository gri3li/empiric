# empiric board up passes its options to TensorBoard, as TensorBoard reads
# them in /data/environment: --samples (samples_per_plugin), --purge
# (purge_orphaned_data), --reload (reload_interval) and --title
# (window_title), by their long names only. Without them, the defaults of TensorBoard, but the title:
# the file of the graph. board status tells them, from the command line of
# the board; mount status has no such fields.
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
expect "$("$EMPIRIC" board status -o samples,purge,reload,title "$VFS")" "$(printf -- '-\ttrue\t5\tgraph.pbtxt')" \
    "the defaults in board status"
expect_ok "$EMPIRIC" board down "$VFS"
expect_ok "$EMPIRIC" board up --listen ":$board" --samples scalars=0 --samples images=5,histograms=7 \
    --purge false --reload 0.5 --title attention "$VFS"
expect "$(flags)" '{"histograms": 7, "images": 5, "scalars": 0} False 0.5 attention' "the options given"
expect "$("$EMPIRIC" board status "$VFS" | tail -4)" "samples scalars=0,images=5,histograms=7
purge   false
reload  0.5
title   attention" "the options given in board status"
expect_ok "$EMPIRIC" board down "$VFS"
expect_error "scalars: not plugin=n" "$EMPIRIC" board up --samples scalars "$VFS"
expect_error "scalars=x: not plugin=n" "$EMPIRIC" board up --samples scalars=x "$VFS"
expect_error "--reload" "$EMPIRIC" board up --reload -1 "$VFS"
expect_error "--purge" "$EMPIRIC" board up --purge maybe "$VFS"
expect_error "not expected" "$EMPIRIC" board up -s scalars=0 "$VFS"
"$EMPIRIC" board up --help | awk '/^Options:/ { on = 1 } on && NF { print $1 }' | tr -d , | grep -v '^Options:$' >"$WORK/options"
expect "$(grep -n -- '--field\|-o' "$WORK/options" | head -1 | cut -d: -f1)" \
    "$(($(grep -n -- '--samples' "$WORK/options" | cut -d: -f1) - 1))" "-o right above --samples"
expect_error "samples not in" "$EMPIRIC" mount status -o samples "$VFS"
expect "$("$EMPIRIC" mount status "$VFS" | tail -1 | cut -d' ' -f1)" "log" "the last field of a mount"
