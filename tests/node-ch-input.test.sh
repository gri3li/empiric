# empiric node ch --input n=x replaces the input n, 0 the first.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN --input x --input w
expect_ok "$EMPIRIC" node ch nodes/y.pbtxt --input 1=z
expect "$(field nodes/y.pbtxt input)" "x z" "the inputs of y"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "15" "y for x=3: 3 * (3 + 2)"
