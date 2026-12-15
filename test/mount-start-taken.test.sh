# empiric mount start refuses a directory that empiricd mounts already, with
# exit code 1.
. "$(dirname "$0")/lib.sh"
start
expect_error "there already" "$EMPIRIC" mount start --log-file "$WORK/log" "$GRAPH" "$VFS"
