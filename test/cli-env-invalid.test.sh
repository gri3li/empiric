# A variable out of range, such as EMPIRIC_PORT=70000, exits 2: CLI11 alone
# would drop it in silence and take the default.
. "$(dirname "$0")/lib.sh"
code=0
out=$(EMPIRIC_PORT=70000 "$EMPIRICD" --graph example/mul.pbtxt --mountpoint "$VFS" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "empiricd: --port: 70000 not in 1..65535" "the message"
