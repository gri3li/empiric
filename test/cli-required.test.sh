# empiricd without --graph exits 2 and names the option.
. "$(dirname "$0")/lib.sh"
code=0
out=$("$EMPIRICD" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "empiricd: --graph is required" "the message"
