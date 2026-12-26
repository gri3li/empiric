# empiric fn mk --from and --from-loop need only the scope, and what it takes
# and gives, to be right: with a broken node elsewhere they do the same, and
# with one in the scope they tell of it.
. "$(dirname "$0")/lib/lib.sh"
broken() {
    echo 'node { name: "bad" op: "Neg" input: "gone" }'
}
layer() {
    cat <<'EOF'
node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
node { name: "layer/m" op: "Mul" input: "x" input: "x" }
node { name: "layer/n" op: "Neg" input: "layer/m" }
node { name: "y" op: "Neg" input: "layer/n" }
EOF
}
cp tests/data/loop.pbtxt "$WORK/loop.pbtxt"
broken >>"$WORK/loop.pbtxt"
start tests/data/loop.pbtxt
expected=$("$EMPIRIC" fn mk --dry-run "$VFS/library/Loop" --from-loop "$VFS/nodes/loop")
stop
start "$WORK/loop.pbtxt"
expect "$("$EMPIRIC" fn mk --dry-run "$VFS/library/Loop" --from-loop "$VFS/nodes/loop")" "$expected" \
    "--from-loop beside a broken node"
stop
{
    layer
    broken
} >"$WORK/layer.pbtxt"
start "$WORK/layer.pbtxt"
expect "$("$EMPIRIC" fn mk --dry-run "$VFS/library/Layer" --from "$VFS/nodes/layer")" "mk library/Layer/function.pbtxt
mk library/Layer/nodes/m.pbtxt
mk library/Layer/nodes/n.pbtxt
mk nodes/layer.pbtxt
rm nodes/layer/m.pbtxt
rm nodes/layer/n.pbtxt
ch nodes/y.pbtxt" "--from beside a broken node"
stop
{
    layer
    echo 'node { name: "layer/bad" op: "Neg" input: "gone" }'
} >"$WORK/layer.pbtxt"
start "$WORK/layer.pbtxt"
expect_error "gone" "$EMPIRIC" fn mk --dry-run "$VFS/library/Layer" --from "$VFS/nodes/layer"
