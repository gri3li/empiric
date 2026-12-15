# empiric -v says what it runs and where, after the command too.
. "$(dirname "$0")/lib.sh"
start
out=$("$EMPIRIC" run "$VFS/nodes/y.pbtxt" -i x=3 -v 2>&1 >/dev/null)
expect "$out" "empiric: run y on grpc://127.0.0.1:$PORT" "the message of -v"
expect "$("$EMPIRIC" run "$VFS/nodes/y.pbtxt" -i x=3 2>&1)" "6" "y without -v, with nothing on stderr"
