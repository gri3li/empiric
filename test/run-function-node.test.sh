# A node in the body of a function is not run alone, and has no shebang.
. "$(dirname "$0")/lib.sh"
start example/square.pbtxt
file=$(find "$VFS/functions" -name '*.pbtxt' -path '*/functions/*/*' | head -n 1)
expect_error "not run alone" "$EMPIRIC" node run "$file"
expect "$(head -n 1 "$file")" "node {" "the first line"
