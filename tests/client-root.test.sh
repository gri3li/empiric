# A client finds the root of a mount by .empiric/, as git finds .git/: a
# directory with graph.pbtxt and nodes/ alone is not one.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir -p "$WORK/copy/nodes"
cp "$VFS/graph.pbtxt" "$WORK/copy/graph.pbtxt"
cp "$VFS/nodes/y.pbtxt" "$WORK/copy/nodes/y.pbtxt"
expect_error "$WORK/copy/nodes/y.pbtxt: not a node of a mount of empiricd" \
    "$EMPIRIC" node show "$WORK/copy/nodes/y.pbtxt"
expect "$("$EMPIRIC" node show --field file --inputs "$VFS/nodes/y.pbtxt")" "$VFS/nodes/x.pbtxt
$VFS/nodes/w.pbtxt" "the inputs in the mount"
