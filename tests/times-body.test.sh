# A node of the body of a function has a time as a node of nodes/: one written
# is new, the others keep theirs; one moved, or of a function that is renamed,
# is a new file.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
body=library/SquareOf/nodes
expect_ok touch -d '2020-01-02 03:04:05 UTC' $body/mul.pbtxt
expect_ok "$EMPIRIC" node mk $body/n.pbtxt Neg --input mul
[ "$(stat -c %Y $body/n.pbtxt)" -gt 1577934245 ] || fail "the mtime of n is not now"
expect "$(stat -c %Y $body/mul.pbtxt)" "1577934245" "the mtime of mul after n came"
expect_ok mv $body/mul.pbtxt $body/m.pbtxt
[ "$(stat -c %Y $body/m.pbtxt)" -gt 1577934245 ] || fail "the mtime of m, once mul, is not now"
expect_ok touch -d '2020-01-02 03:04:05 UTC' $body/m.pbtxt
expect_ok mv library/SquareOf library/Sq
[ "$(stat -c %Y library/Sq/nodes/m.pbtxt)" -gt 1577934245 ] || fail "the mtime after mv of the function is not now"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "9" "the run of y"
cd /
