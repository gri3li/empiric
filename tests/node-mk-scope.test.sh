# empiric node mk in a scope that does not exist says how to make it; one
# made by mkdir serves.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_error "no scope nodes/s; --mkdir makes it" "$EMPIRIC" node mk nodes/s/p.pbtxt Placeholder --attr dtype=float
mkdir nodes/s
expect_ok "$EMPIRIC" node mk nodes/s/p.pbtxt Placeholder --attr dtype=float --attr 'shape=[? 3]'
