# A node file runs itself: its shebang calls empiric node run.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(head -n 1 "$VFS/nodes/y.pbtxt")" "#!/usr/bin/env -S empiric node run" "the first line"
expect "$(PATH="$ROOT/build/bin:$PATH" "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "./y.pbtxt"
