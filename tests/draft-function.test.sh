# There are drafts beside the file of a function too: sed -i changes it, mv of a
# draft onto it writes it, and the file itself does not go aside, as a function
# has always one.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
f=$VFS/library/SquareOf
expect_ok sed -i 's/^  name: "SquareOf"$/&\n  description: "The square."/' "$f/function.pbtxt"
grep -q 'description: "The square."' "$GRAPH" || fail "sed -i did not change the function"
expect "$(names "$f")" "function.pbtxt nodes" "no draft is left"
sed 's/The square/A square/' "$f/function.pbtxt" >"$f/new"
expect "$(names "$f")" "function.pbtxt new nodes" "library/SquareOf/ with a draft"
! grep -q 'A square' "$GRAPH" || fail "the draft is in the graph"
expect_error "Directory not empty" rmdir "$f"
expect_ok mv "$VFS/library/SquareOf" "$VFS/library/Sq"
f=$VFS/library/Sq
grep -q 'A square' "$f/new" || fail "the draft did not follow the function"
expect_ok mv "$f/new" "$f/function.pbtxt"
grep -q 'A square' "$GRAPH" || fail "mv of the draft did not write the function"
echo 'not a function' >"$f/bad"
expect_error "Operation not permitted" mv "$f/bad" "$f/function.pbtxt"
[ -e "$f/bad" ] || fail "the refused draft is gone"
expect_ok rm "$f/bad"
expect_error "Operation not permitted" mv "$f/function.pbtxt" "$f/function.pbtxt~"
expect_log "the file of a function stays with it"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3)" "9" "y"
