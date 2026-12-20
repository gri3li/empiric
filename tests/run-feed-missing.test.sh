# A placeholder with no value is the error of TensorFlow, and exit 1.
. "$(dirname "$0")/lib/lib.sh"
start
expect_error "You must feed a value for placeholder" "$EMPIRIC" node run "$VFS/nodes/y.pbtxt"
code=0
"$EMPIRIC" node run "$VFS/nodes/y.pbtxt" >/dev/null 2>&1 || code=$?
expect "$code" "1" "the exit code"
