# empiric fn mk --from and --from-loop keep the comments of the nodes they
# move into a body: both write the whole graph file at once, which once left
# the comments of bodies out.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/scopes.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" node ch nodes/layer/mul.pbtxt --comment 'Комментарий тела.' --comment 'Two.'
expect_ok "$EMPIRIC" fn mk library/Layer --from nodes/layer --call call
expect "$(sed -n 1,2p library/Layer/nodes/mul.pbtxt)" "$(printf '%s\n' '# Комментарий тела.' '# Two.')" \
    "the comment after --from"
grep -q '# Комментарий тела\.' "$GRAPH" || fail "the saved file lost the comment of --from"
cd "$ROOT"
stop

start tests/data/loop.pbtxt
cd "$VFS"
expect_ok "$EMPIRIC" node ch nodes/loop/add.pbtxt --comment 'Шаг счётчика.'
expect_ok "$EMPIRIC" node ch nodes/loop/step/mul.pbtxt --comment 'In the If of the body.'
expect_ok "$EMPIRIC" fn mk library/Loop --from-loop nodes/loop
expect "$(sed -n 1p library/Loop/nodes/add.pbtxt)" "# Шаг счётчика." "the comment after --from-loop"
grep -q '# In the If of the body\.' "$GRAPH" || fail "the comment in a branch of the If is lost"
cd /
