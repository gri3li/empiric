# .empiric/ has the graph and what the mount is: server, and logdir,
# <graph>.events next to the graph, which empiricd creates.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(names "$VFS/.empiric")" "graph.pb logdir op-libraries server" ".empiric/"
expect "$(cat "$VFS/.empiric/logdir")" "$WORK/graph.events" "the logdir"
[ -d "$WORK/graph.events" ] || fail "no $WORK/graph.events"
