# mv renames a function, and all that call it follow, an attribute of a While
# and a node of another body too; to the name of an op, of another function or
# to a bad name it fails, not as if of a move into itself, and changes nothing.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" fn mk library/Twice --input x:float
expect_ok "$EMPIRIC" node mk library/Twice/nodes/a.pbtxt SquareOf --input x
expect_ok "$EMPIRIC" node mk nodes/w.pbtxt While --input x --attr cond=SquareOf --attr body=SquareOf \
    --attr 'T=[float]'
expect_ok mv library/SquareOf library/Sq
expect "$(names library)" "Sq Twice" "library/ after mv"
expect "$(field nodes/y.pbtxt op)" "Sq" "the call"
expect "$(field library/Twice/nodes/a.pbtxt op)" "Sq" "the call in a body"
expect "$(grep -c 'func { name: "Sq" }' nodes/w.pbtxt)" "2" "the cond and body of the While"

cp "$GRAPH" "$WORK/before"
expect_error "Operation not permitted" mv library/Sq library/MatMul
expect_log "MatMul is an op of TensorFlow"
expect_error "Operation not permitted" mv library/Sq library/Twice
expect_error "Operation not permitted" mv library/Sq 'library/bad name'
expect_log "a bad name of a function: 'bad name'"
cmp -s "$GRAPH" "$WORK/before" || fail "a refused mv changed the graph"
cd /
