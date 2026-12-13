# What is not in the layout or the graph is not there.
. "$(dirname "$0")/lib.sh"
start
for path in nodes/y nodes/nope.pbtxt nope functions/nope.pbtxt; do
    [ ! -e "$VFS/$path" ] || fail "$path is there"
done
