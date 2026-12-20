# --listen [::1]:<port> listens at the loopback of IPv6 only.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/mul.pbtxt --listen "[::1]:$PORT"
expect "$(listening "$PORT")" "00000000000000000000000001000000" "the address of the server"
expect "$(cat "$VFS/.empiric/server")" "grpc://[::1]:$PORT" "the file server"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "a run at ::1"
