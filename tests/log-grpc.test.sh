# The messages of gRPC in TensorFlow have their own scope: an empiricd at an
# address not of this machine, 192.0.2.1 of TEST-NET-1, says so as GRPC, then
# TensorFlow and empiricd, without -v: errors are always shown. It exits 1.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/second"
code=0
out=$("$EMPIRICD" tests/data/mul.pbtxt "$WORK/second" --listen "192.0.2.1:$PORT" 2>&1) || code=$?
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
