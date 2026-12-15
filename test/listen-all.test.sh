# --host 0.0.0.0 listens at all the interfaces, as TensorFlow binds them.
. "$(dirname "$0")/lib.sh"
start example/mul.pbtxt --host 0.0.0.0
expect "$(listening "$PORT")" "00000000000000000000000000000000" "the address of the server"
expect "$(cat "$VFS/server")" "grpc://localhost:$PORT" "the file server"
expect "$("$EMPIRIC" run "$VFS/nodes/y.pbtxt" -i x=3 2>/dev/null)" "6" "a run at all the interfaces"
