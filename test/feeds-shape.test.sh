# empiric node feeds prints a shape as a tensor is written, ? for an unknown
# size.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/p.pbtxt Placeholder --attr dtype=int32 --attr 'shape=[? 3]'
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Placeholder --attr dtype=float --attr 'shape=[]'
expect "$("$EMPIRIC" node feeds nodes/p.pbtxt)" "p int32 [? 3]" "the feeds of p"
expect "$("$EMPIRIC" node feeds nodes/s.pbtxt)" "s float []" "the feeds of s"
