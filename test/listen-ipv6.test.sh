# --host ::1 listens at the loopback of IPv6 only.
. "$(dirname "$0")/lib.sh"
start example/mul.pbtxt --host ::1
expect "$(listening "$PORT")" "00000000000000000000000001000000" "the address of the server"
expect "$(cat "$VFS/server")" "grpc://[::1]:$PORT" "the file server"
expect "$("$EMPIRIC" run "$VFS/nodes/y.pbtxt" -i x=3 2>/dev/null)" "6" "a run at ::1"
