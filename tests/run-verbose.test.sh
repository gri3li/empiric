# empiric -vv says what it runs and where, after the command too.
. "$(dirname "$0")/lib/lib.sh"
start
out=$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 -vv 2>&1 >/dev/null)
expect "$out" "empiric: run y on grpc://127.0.0.1:$PORT" "the message of -vv"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>&1)" "6" "y without -vv, with nothing on stderr"
