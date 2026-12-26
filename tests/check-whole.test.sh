# empiric check tells what only TensorFlow finds, once there is nothing else:
# shapes that do not fit and a cycle in the graph, and a function, which no node calls, that
# returns another type than it says.
. "$(dirname "$0")/lib/lib.sh"
cat >"$WORK/shapes.pbtxt" <<'EOF'
node {
  name: "a"
  op: "Placeholder"
  attr { key: "dtype" value { type: DT_FLOAT } }
  attr { key: "shape" value { shape { dim { size: 2 } dim { size: 3 } } } }
}
node { name: "m" op: "MatMul" input: "a" input: "a" }
EOF
start "$WORK/shapes.pbtxt"
expect_error "graph.pbtxt: Dimensions must be equal" "$EMPIRIC" check "$VFS"
stop
cat >"$WORK/cycle.pbtxt" <<'EOF'
node { name: "a" op: "Neg" input: "b" attr { key: "T" value { type: DT_FLOAT } } }
node { name: "b" op: "Neg" input: "a" attr { key: "T" value { type: DT_FLOAT } } }
EOF
start "$WORK/cycle.pbtxt"
expect_error "cycle" "$EMPIRIC" check "$VFS"
stop
cat >"$WORK/ret.pbtxt" <<'EOF'
library {
  function {
    signature {
      name: "F"
      input_arg { name: "a" type: DT_FLOAT }
      output_arg { name: "b" type: DT_DOUBLE }
    }
    node_def { name: "neg" op: "Neg" input: "a" }
    ret { key: "b" value: "neg:y:0" }
  }
}
EOF
start "$WORK/ret.pbtxt"
expect_error "library/F/function.pbtxt: " "$EMPIRIC" check "$VFS"
