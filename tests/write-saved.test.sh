# Every change is saved to the graph file.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/z.pbtxt" 'op: "Identity" input: "y"'
grep -q 'name: "z"' "$GRAPH" || fail "the graph file has no z"
