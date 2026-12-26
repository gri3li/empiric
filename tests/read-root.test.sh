# The root has .empiric/, library/, nodes/ and resources/.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(names "$VFS")" ".empiric library nodes resources" "the root"
