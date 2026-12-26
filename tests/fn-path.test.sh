# The commands of empiric fn take a function by its path, as those of node take
# a node: its directory, with a slash too, its file, or from library/ the name of
# the directory. A name alone is refused with the path as a hint, whatever the
# current directory is; so is what is no function.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
name() { "$EMPIRIC" fn show --field name "$1"; }
cd "$VFS"
expect "$(name library/SquareOf/)" "SquareOf" "a slash at the end"
expect "$(name library/SquareOf/function.pbtxt)" "SquareOf" "its file"
for command in show ch rm; do
    expect_error "SquareOf: not a function of library/ of a mount of empiricd
hint: library/SquareOf" "$EMPIRIC" fn $command SquareOf
done
expect_error "hint: library/Twice" "$EMPIRIC" fn mk Twice
expect "$(names library)" "SquareOf" "library/ after a refused mk"
cd library
expect "$(name SquareOf)" "SquareOf" "from library/"
expect_ok "$EMPIRIC" fn mk Twice
expect "$(names .)" "SquareOf Twice" "library/ after mk"
cd ../nodes
expect_error "hint: ../library/SquareOf" "$EMPIRIC" fn show SquareOf
expect "$("$EMPIRIC" fn show --callers --field file ../library/SquareOf)" "y.pbtxt" "from nodes/"
expect_error "y.pbtxt: not a function" "$EMPIRIC" fn show ./y.pbtxt
cd /
out=$("$EMPIRIC" fn show SquareOf 2>&1) && fail "a name out of a mount: $out"
case $out in *hint:*) fail "a hint out of a mount: $out" ;; esac
