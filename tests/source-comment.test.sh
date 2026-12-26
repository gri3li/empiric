# In the graph file the lines of # right above `node {` are the comment of that
# node; a blank line parts a comment from the node below it.
. "$(dirname "$0")/lib/lib.sh"
start
{
    echo '# Not of x: a blank line follows.'
    echo
    sed '/^node {$/{N;/name: "w"/s/^/# The weight.\n# Two.\n/;}' tests/data/mul.pbtxt
} >"$WORK/graph"
grep -q '^# The weight.$' "$WORK/graph" || fail "the test did not add the comment: $(cat "$WORK/graph")"
expect_ok cp "$WORK/graph" "$GRAPH"
expect "$(sed -n 3,4p "$VFS/nodes/w.pbtxt")" "$(printf '%s\n' '# The weight.' '# Two.')" "the comment of w"
expect "$(sed -n 3p "$VFS/nodes/x.pbtxt")" "# y = x * w" "x, with its comment of the example only"
expect_ok touch "$VFS/nodes/w.pbtxt"
grep -q 'Not of x' "$GRAPH" && fail "the comment above the blank line is kept"
grep -q '^# The weight.$' "$GRAPH" || fail "the comment of w is not saved"
