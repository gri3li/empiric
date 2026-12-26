# A node of the body of a function has times as a node of nodes/: touch sets
# its mtime, kept by a move of the node and of its function and by a restart;
# a node written is new; the files of the mount show none, and a run takes
# the function as it was.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
body=library/SquareOf/nodes
expect_ok touch -d '2020-01-02 03:04:05 UTC' $body/mul.pbtxt
expect "$(stat -c %Y $body/mul.pbtxt)" "1577934245" "the mtime of mul"
[ "$(stat -c %Z $body/mul.pbtxt)" -gt 1577934245 ] || fail "the ctime of mul is not now"
expect_ok "$EMPIRIC" node mk $body/n.pbtxt Neg --input mul
[ "$(stat -c %Y $body/n.pbtxt)" -gt 1577934245 ] || fail "the mtime of n is not now"
expect "$(stat -c %Y $body/mul.pbtxt)" "1577934245" "the mtime of mul after n came"
expect_ok mv $body/mul.pbtxt $body/m.pbtxt
expect "$(stat -c %Y $body/m.pbtxt)" "1577934245" "the mtime of m, once mul"
expect_ok "$EMPIRIC" fn mv SquareOf Sq
expect "$(stat -c %Y library/Sq/nodes/m.pbtxt)" "1577934245" "the mtime after fn mv"
grep -q _mtime library/Sq/nodes/m.pbtxt && fail "a file of the mount shows times"
grep -q _mtime "$GRAPH" || fail "the graph file has no times"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "9" "the run of y"
cd "$WORK"
stop
cp "$GRAPH" "$WORK/saved.pbtxt"
start "$WORK/saved.pbtxt"
expect "$(stat -c %Y "$VFS/library/Sq/nodes/m.pbtxt")" "1577934245" "the mtime after a restart"
