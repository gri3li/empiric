# The file server has the address of the server of the mount.
. "$(dirname "$0")/lib.sh"
start
expect "$(cat "$VFS/server")" "grpc://localhost:$PORT" "server"
