# A port in use is an error, never another port in its place: it names the
# process that holds it, and its hint gives a free one. empiricd says so in
# its log and exits 1; empiric mount start says so before it starts empiricd.
. "$(dirname "$0")/lib.sh"
start
mkdir "$WORK/two"
cp example/mul.pbtxt "$WORK/two.pbtxt"
expect_error "127.0.0.1:$PORT is in use by empiricd $PID
hint: --listen 127.0.0.1:$((PORT + 1)) is free" \
    "$EMPIRIC" mount start "$WORK/two.pbtxt" "$WORK/two" --listen ":$PORT"
code=0
out=$("$EMPIRICD" "$WORK/two.pbtxt" "$WORK/two" --listen ":$PORT" 2>&1) || code=$?
expect "$code" "1" "the exit code of empiricd"
case $out in
*"--listen: 127.0.0.1:$PORT is in use by empiricd $PID"*) ;;
*) fail "empiricd says nothing of the port in use: $out" ;;
esac
mountpoint -q "$WORK/two" && fail "a mount at two"
true
