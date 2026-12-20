# By default the server listens at 127.0.0.1 only, not at all the interfaces,
# which TensorFlow binds: the bind() of empiricd puts the address in place.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(listening "$PORT")" "0000000000000000FFFF00000100007F" "the address of the server"
expect "$(cat "$VFS/.empiric/server")" "grpc://127.0.0.1:$PORT" "the file server"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "a run at 127.0.0.1"
