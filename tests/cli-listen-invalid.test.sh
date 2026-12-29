# A --listen that is not <host>:<port>, <host> or :<port> exits 2, before
# anything is mounted, and says what is wrong. What is refused, and how, is in
# endpoint_test.cc.
. "$(dirname "$0")/lib/lib.sh"
code=0
out=$("$EMPIRICD" --listen 1561 tests/data/mul.pbtxt "$VFS" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$(untimed "$out")" \
    "ERROR   EMPIRICD   --listen: 1561: the host is not an address of IPv4 or IPv6; a port alone is :1561" \
    "the message"
