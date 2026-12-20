# rm of a VariableV2 is refused: TensorFlow destroys it only with its container.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt
on_server v/assign
expect_error "Operation not permitted" rm "$VFS/resources/v"
expect "$(cat "$VFS/resources/v")" "5" "v"
