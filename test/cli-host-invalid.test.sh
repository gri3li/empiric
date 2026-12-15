# A host that is not a numeric address exits 2, before anything is mounted.
. "$(dirname "$0")/lib.sh"
code=0
out=$("$EMPIRICD" --host localhost example/mul.pbtxt "$VFS" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "empiricd: --host: localhost: not an address of IPv4 or IPv6" "the message"
