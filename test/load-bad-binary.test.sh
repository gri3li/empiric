# A binary file that is not a GraphDef, such as a SavedModel, exits 1.
. "$(dirname "$0")/lib.sh"
printf 'not a graph' >"$WORK/bad.pb"
mkdir -p "$VFS"
code=0
"$EMPIRICD" --graph "$WORK/bad.pb" --mountpoint "$VFS" --port "$PORT" >"$LOG" 2>&1 || code=$?
expect "$code" "1" "the exit code"
expect_log "$WORK/bad.pb: not a GraphDef in the binary format"
