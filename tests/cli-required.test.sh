# empiricd without source exits 2 and names the argument.
. "$(dirname "$0")/lib/lib.sh"
code=0
out=$("$EMPIRICD" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$(untimed "$out")" "ERROR   EMPIRICD   source is required" "the message"
