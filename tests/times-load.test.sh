# The nodes of a graph without times have the time of its file, not 1970, as
# have .empiric/graph.pb, the directories and .empiric/server.
. "$(dirname "$0")/lib/lib.sh"
start
file=$(stat -c %Y "$GRAPH")
for path in nodes/y.pbtxt .empiric/graph.pb nodes . .empiric/server; do
    expect "$(stat -c %Y "$VFS/$path")" "$file" "the mtime of $path"
done
