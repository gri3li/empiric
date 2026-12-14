# A port out of range exits 2, before anything is mounted.
. "$(dirname "$0")/lib.sh"
code=0
out=$("$EMPIRICD" --port 70000 example/mul.pbtxt "$VFS" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "empiricd: --port: Value 70000 not in range [1 - 65535]" "the message"
