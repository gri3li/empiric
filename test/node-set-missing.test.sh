# empiric node set on no node says that empiric node mk makes one.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_error "no node; empiric node mk makes it" "$EMPIRIC" node set nodes/nope.pbtxt --attr T=float
