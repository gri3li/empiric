# --listen takes <host> or :<port> alone, the rest by default: 127.0.0.1 and
# 1561 for empiricd.
. "$(dirname "$0")/lib.sh"
start test/data/mul.pbtxt --listen ":$PORT"
expect "$(cat "$VFS/.empiric/server")" "grpc://127.0.0.1:$PORT" "the server of :$PORT"
