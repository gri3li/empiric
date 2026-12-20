# In graph.pbtxt the lines of # right above `node {` are the comment of that
# node; a blank line parts a comment from the node below it.
. "$(dirname "$0")/lib/lib.sh"
start
{
    echo '# Not of x: a blank line follows.'
    echo
    sed '/^node {$/{N;/name: "w"/s/^/# The weight.\n# Two.\n/;}' "$VFS/graph.pbtxt"
} >"$WORK/graph"
grep -q '^# The weight.$' "$WORK/graph" || fail "the test did not add the comment: $(cat "$WORK/graph")"
expect_ok cp "$WORK/graph" "$VFS/graph.pbtxt"
expect "$(sed -n 3,4p "$VFS/nodes/w.pbtxt")" "$(printf '%s\n' '# The weight.' '# Two.')" "the comment of w"
expect "$(sed -n 3p "$VFS/nodes/x.pbtxt")" "# y = x * w" "x, with its comment of the example only"
grep -q 'Not of x' "$VFS/graph.pbtxt" && fail "the comment above the blank line is kept"
cat "$VFS/graph.pbtxt" >"$WORK/again"
expect_ok cp "$WORK/again" "$VFS/graph.pbtxt"
expect "$(cat "$VFS/graph.pbtxt")" "$(cat "$WORK/again")" "graph.pbtxt written back as read"
