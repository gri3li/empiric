# A value that is not of the type of its output is a wrong command line: exit 2.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "not a number" "$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=abc
code=0
"$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=abc >/dev/null 2>&1 || code=$?
expect "$code" "2" "the exit code"
