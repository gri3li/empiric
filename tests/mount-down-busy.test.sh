# empiric mount down, as umount, does not stop a busy mount: it lists the
# processes in it; --lazy stops it all the same.
. "$(dirname "$0")/lib/lib.sh"
cp tests/data/mul.pbtxt "$WORK/graph.pbtxt"
mkdir -p "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/log" "$WORK/graph.pbtxt" "$VFS" --listen "127.0.0.1:$PORT"
(cd "$VFS/nodes" && exec sleep 60) &
sleeper=$!
trap 'kill "$sleeper" 2>/dev/null || true; "$EMPIRIC" mount down --lazy "$VFS" >/dev/null 2>&1 || true; cleanup' EXIT
while [ "$(readlink "/proc/$sleeper/cwd")" != "$VFS/nodes" ]; do sleep 0.05; done
expect_error "$VFS is busy:
  sleep $sleeper: its current directory is $VFS/nodes
hint: cd to a directory outside $VFS and close the files there, or empiric mount down --lazy $VFS" \
    "$EMPIRIC" mount down "$VFS"
mountpoint -q "$VFS" || fail "a busy mount was stopped"
expect_ok "$EMPIRIC" mount down --lazy "$WORK/graph.pbtxt"
mountpoint -q "$VFS" && fail "still mounted after --lazy"
true
