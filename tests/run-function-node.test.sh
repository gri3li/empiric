# A node in the body of a function is not run alone, and has no shebang.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
file=$(find "$VFS/library" -name '*.pbtxt' -path '*/nodes/*' | head -n 1)
expect_error "not run alone" "$EMPIRIC" node run "$file"
expect "$(head -n 1 "$file")" "node {" "the first line"
