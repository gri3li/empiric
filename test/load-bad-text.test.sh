# A graph file that is not a GraphDef exits 1, with its file, line and column.
. "$(dirname "$0")/lib.sh"
printf '%s\n' 'node {' '  nam: "x"' '}' >"$WORK/bad.pbtxt"
mkdir -p "$VFS"
code=0
"$EMPIRICD" --graph "$WORK/bad.pbtxt" --mountpoint "$VFS" --port "$PORT" >"$LOG" 2>&1 || code=$?
expect "$code" "1" "the exit code"
expect_log "$WORK/bad.pbtxt:2:6: Message type \"tensorflow.NodeDef\" has no field named \"nam\""
