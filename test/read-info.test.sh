# .empiric/ has what the mount is, one value per file: server, and logdir,
# logs/ next to the graph by default.
. "$(dirname "$0")/lib.sh"
start
expect "$(names "$VFS/.empiric")" "logdir server" ".empiric/"
expect "$(cat "$VFS/.empiric/logdir")" "$WORK/logs" "the default logdir"
stop
start example/mul.pbtxt --logdir "$WORK/runs/a/"
expect "$(cat "$VFS/.empiric/logdir")" "$WORK/runs/a" "the logdir of --logdir"
