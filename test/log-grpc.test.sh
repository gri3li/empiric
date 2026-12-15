# The messages of gRPC in TensorFlow have their own scope: a second empiricd
# on a busy port says so as GRPC, then TensorFlow and empiricd, without -v:
# errors are always shown. It exits 1.
. "$(dirname "$0")/lib.sh"
start
mkdir -p "$WORK/second"
code=0
out=$("$EMPIRICD" example/mul.pbtxt "$WORK/second" --listen "127.0.0.1:$PORT" 2>&1) || code=$?
expect "$code" "1" "the exit code"
out=$(untimed "$out")
case $out in
*"ERROR   GRPC       Failed to add port"*) ;;
*) fail "no error of GRPC: $out" ;;
esac
case $out in
*"ERROR   EMPIRICD   server: Could not start gRPC server"*) ;;
*) fail "no error of EMPIRICD: $out" ;;
esac
