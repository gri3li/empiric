# A graph whose directory takes no <graph>.logs/ is an error of mount up with
# --log-file in its hint; --log-file mounts it.
. "$(dirname "$0")/lib/lib.sh"
mkdir -p "$WORK/ro" "$VFS"
cp tests/data/mul.pbtxt "$WORK/ro/graph.pbtxt"
: >"$WORK/ro/graph.logs" # a file: no directory there, for root too
expect_error "hint: --log-file <file> names another place" \
    "$EMPIRIC" mount up --listen "127.0.0.1:$PORT" "$WORK/ro/graph.pbtxt" "$VFS"
expect_ok "$EMPIRIC" mount up --log-file "$WORK/log" --listen "127.0.0.1:$PORT" "$WORK/ro/graph.pbtxt" "$VFS"
expect_ok "$EMPIRIC" mount down "$VFS"
