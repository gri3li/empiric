# A node file: the shebang, a blank line, then the node as in the graph file,
# `node { ... }`. A message is on one line if it fits in 80 columns.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$(cat "$VFS/nodes/y.pbtxt")" "$(cat <<'TEXT'
#!/usr/bin/env -S empiric node run

node {
  name: "y"
  op: "Mul"
  input: "x"
  input: "w"
  attr { key: "T" value { type: DT_FLOAT } }
}
TEXT
)" "nodes/y.pbtxt"
expect "$(cat "$VFS/nodes/w.pbtxt")" "$(cat <<'TEXT'
#!/usr/bin/env -S empiric node run

node {
  name: "w"
  op: "Const"
  attr { key: "dtype" value { type: DT_FLOAT } }
  attr {
    key: "value"
    value { tensor { dtype: DT_FLOAT tensor_shape { } float_val: 2 } }
  }
}
TEXT
)" "nodes/w.pbtxt, with an attribute too long for one line"
