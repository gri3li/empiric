# empiric node ch infers N of AddN anew when the inputs change.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt AddN --input x --input w
expect_ok "$EMPIRIC" node ch nodes/z.pbtxt --add-input w
grep -q 'key: "N" value { i: 3 }' nodes/z.pbtxt || fail "N of z: $(cat nodes/z.pbtxt)"
expect_ok "$EMPIRIC" node ch nodes/z.pbtxt --rm-input 0
expect "$(field nodes/z.pbtxt input)" "w w" "the inputs of z"
