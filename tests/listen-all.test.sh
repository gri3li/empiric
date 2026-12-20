# --listen 0.0.0.0:<port> listens at all the interfaces, as TensorFlow binds them.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/mul.pbtxt --listen "0.0.0.0:$PORT"
expect "$(listening "$PORT")" "00000000000000000000000000000000" "the address of the server"
expect "$(cat "$VFS/.empiric/server")" "grpc://localhost:$PORT" "the file server"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "a run at all the interfaces"
