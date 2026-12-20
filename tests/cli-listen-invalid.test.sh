# A --listen that is not <host>:<port>, <host> or :<port> exits 2, before
# anything is mounted, and says what is wrong.
. "$(dirname "$0")/lib/lib.sh"

# refused <listen> <message>
refused() {
    code=0
    out=$("$EMPIRICD" --listen "$1" tests/data/mul.pbtxt "$VFS" 2>&1) || code=$?
    expect "$code" "2" "the exit code for $1"
    expect "$(untimed "$out")" "ERROR   EMPIRICD   --listen: $1: $2" "the message for $1"
}

refused 1561 "the host is not an address of IPv4 or IPv6; a port alone is :1561"
refused 127.0.0.1:70000 "the port is not in 1..65535"
refused 127.0.0.1:x "the port is not in 1..65535"
refused localhost:1561 "the host is not an address of IPv4 or IPv6"
refused ::1:1561 "an address of IPv6 goes in brackets, [::1]:1561"
refused "[::1:1561" "not [<host>]:<port>"
refused 127.0.0.1: "the port is not in 1..65535"
