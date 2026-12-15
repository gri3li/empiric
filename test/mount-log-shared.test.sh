# Two empiricd of empiric mount start write to one log by default, and the pid
# of each starts its lines; empiric mount status gives that pid and the log.
. "$(dirname "$0")/lib.sh"
export HOME=$WORK
log=$WORK/.local/state/empiric/empiricd.log
mkdir -p "$WORK/one" "$WORK/two"
cp example/mul.pbtxt "$WORK/one.pbtxt"
cp example/mul.pbtxt "$WORK/two.pbtxt"
expect_ok "$EMPIRIC" mount start --listen "127.0.0.1:$PORT" "$WORK/one.pbtxt" "$WORK/one"
expect_ok "$EMPIRIC" mount start --listen "127.0.0.1:$((PORT + 1000))" "$WORK/two.pbtxt" "$WORK/two"
for name in one two; do
    status=$("$EMPIRIC" mount status "$WORK/$name")
    pid=$(printf '%s\n' "$status" | sed -n 's/^  pid     //p')
    case $status in
    *"  log     $log"*) ;;
    *) fail "the log of $name: $status" ;;
    esac
    grep -q "\[$pid\] *INFO    EMPIRICD   mounted at $WORK/$name," "$log" ||
        fail "no line of $name with its pid $pid: $(cat "$log")"
done
expect_ok "$EMPIRIC" mount stop "$WORK/one"
expect_ok "$EMPIRIC" mount stop "$WORK/two"
