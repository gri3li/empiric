# A variable with a bad value, such as TFVFS_PORT=abc, exits 2: CLI11 alone
# would skip it and take the default.
. "$(dirname "$0")/lib.sh"
code=0
out=$(TFVFS_PORT=abc "$TFVFSD" --graph example/mul.pbtxt --mountpoint "$VFS" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "tfvfsd: \$TFVFS_PORT: abc is not a value of --port" "the message"
