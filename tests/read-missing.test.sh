# What is not in the layout or the graph is not there.
. "$(dirname "$0")/lib/lib.sh"
start
for path in nodes/y nodes/nope.pbtxt nope library/nope/function.pbtxt library/SquareOf/f.pbtxt; do
    [ ! -e "$VFS/$path" ] || fail "$path is there"
done
