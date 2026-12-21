# empiric node rm --recursive removes the nodes that take a node, and theirs, a control
# input too; --dry-run prints them in the order of removal and removes none.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/z.pbtxt Identity --input y
expect_ok "$EMPIRIC" node mk nodes/c.pbtxt NoOp --input ^z
expect "$("$EMPIRIC" node rm --recursive --dry-run nodes/y.pbtxt | tr '\n' ' ')" "nodes/c.pbtxt nodes/z.pbtxt nodes/y.pbtxt " "the order"
expect "$(names nodes)" "c.pbtxt tmp w.pbtxt x.pbtxt y.pbtxt z.pbtxt" "the nodes after --dry-run"
expect_ok "$EMPIRIC" node rm --recursive nodes/y.pbtxt
expect "$(names nodes)" "tmp w.pbtxt x.pbtxt" "the nodes left"
