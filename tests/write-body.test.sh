# A node of the body of a function is written, removed and moved as a node of
# the graph, with inputs as a body has them, and the ret follows a move.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
body=$VFS/library/SquareOf/nodes
expect_ok put "$body/n.pbtxt" 'op: "Neg" input: "mul:z:0" attr { key: "T" value { type: DT_FLOAT } }'
expect "$(names "$body")" "mul.pbtxt n.pbtxt" "the body with n"
grep -q 'name: "n"' "$GRAPH" || fail "the graph file has no n"
expect "$(field "$body/n.pbtxt" input)" "mul:z:0" "the input of n"
expect_error "Invalid argument" put "$body/q.pbtxt" 'op: "Neg" input: "nope:z:0" attr { key: "T" value { type: DT_FLOAT } }'
expect_log "no node nope"
expect_error "Invalid argument" put "$body/q.pbtxt" 'op: "Mulx" input: "x"'
expect_error "Device or resource busy" rm "$body/mul.pbtxt"
expect_log "mul is an input of n"
expect_ok rm "$body/n.pbtxt"
expect_error "Device or resource busy" rm "$body/mul.pbtxt"
expect_log "mul is in the ret of the function SquareOf"
expect_ok mv "$body/mul.pbtxt" "$body/m.pbtxt"
grep -q 'value: "m:z:0"' "$VFS/library/SquareOf/function.pbtxt" || fail "the ret is not of m"
expect_error "Operation not permitted" mv "$body/m.pbtxt" "$VFS/nodes/m.pbtxt"
expect_ok mkdir "$body/s"
expect "$(names "$body")" "m.pbtxt s" "the body with the scope s"
expect_ok rmdir "$body/s"
