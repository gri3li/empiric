# A mode of --debug that is not one is a wrong command line, exit 2, with the
# modes; full-tensor is not one. Nothing is written to the logdir.
. "$(dirname "$0")/lib/lib.sh"
start
for mode in bad full-tensor; do
    code=0
    "$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=1 --debug="$mode" >"$WORK/out" 2>&1 || code=$?
    expect "$code" "2" "the exit code of --debug=$mode"
    grep -q "$mode: not a mode, such as no-tensor, curt-health, concise-health, full-health, shape" "$WORK/out" ||
        fail "the error of --debug=$mode: $(cat "$WORK/out")"
done
expect "$(ls "$WORK/graph.events" | grep -c tfdbg_events || true)" "0" "the dumps"
expect "$("$EMPIRIC" node run --help | grep -c -- '--debug\[=<mode>\]' || true)" "1" "--debug in --help"
