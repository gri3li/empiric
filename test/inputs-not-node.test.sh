# empiric node inputs refuses a file out of a mount, with exit code 1.
. "$(dirname "$0")/lib.sh"
code=0
"$EMPIRIC" node inputs example/mul.pbtxt 2>/dev/null || code=$?
expect "$code" "1" "the exit code"
