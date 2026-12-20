# Writing a node replaces it, and its attributes are inferred too.
. "$(dirname "$0")/lib/lib.sh"
start
expect_ok put "$VFS/nodes/y.pbtxt" 'op: "AddV2" input: "x" input: "w"'
expect "$(field "$VFS/nodes/y.pbtxt" op)" "AddV2" "the op of y"
grep -q 'key: "T"' "$VFS/nodes/y.pbtxt" || fail "y has no T"
