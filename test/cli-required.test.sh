# tfvfsd without --graph exits 2 and names the option and its variable.
. "$(dirname "$0")/lib.sh"
code=0
out=$("$TFVFSD" 2>&1) || code=$?
expect "$code" "2" "the exit code"
expect "$out" "tfvfsd: --graph or \$TFVFS_GRAPH is required" "the message"
