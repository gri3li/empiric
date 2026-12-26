# empiric check tells all that is wrong with a graph at once, each by its file,
# and exits with 1; not a node that only takes a broken one, nor one without the
# attributes that its inputs tell.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
code=0
out=$("$EMPIRIC" check 2>&1) || code=$?
expect "$code" "1" "the exit code"
expect "$out" "nodes/no_input.pbtxt: no node gone
nodes/no_op.pbtxt: no op or function NoSuchOp
nodes/no_function.pbtxt: f: no function Gone; empiric fn mk makes it
nodes/wrong_type.pbtxt: takes x as double, it is float
library/Broken/nodes/neg.pbtxt: no node gone" "the problems"
cd "$ROOT"
stop
cat >"$WORK/twice.pbtxt" <<'EOF'
node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_DOUBLE } } }
node { name: "y" op: "Mul" input: "x" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
EOF
start "$WORK/twice.pbtxt"
cd "$VFS"
expect "$("$EMPIRIC" check nodes 2>&1 || true)" "nodes/y.pbtxt: takes x as float, it is double" \
    "a node that takes x twice"
