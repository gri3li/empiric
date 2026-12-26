# empiric check tells what is wrong in a node itself: an attribute that it needs
# or that its op has not got, the count of its inputs, an output that is not
# there; and the ret of a function that names no node.
. "$(dirname "$0")/lib/lib.sh"
cat >"$WORK/nodes.pbtxt" <<'EOF'
node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
node { name: "no_dtype" op: "Placeholder" }
node { name: "extra" op: "Neg" input: "x" attr { key: "nope" value { i: 1 } } }
node { name: "count" op: "Mul" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
node { name: "output" op: "Neg" input: "x:1" }
library {
  function {
    signature {
      name: "F"
      input_arg { name: "a" type: DT_FLOAT }
      output_arg { name: "b" type: DT_FLOAT }
    }
    ret { key: "b" value: "gone:y:0" }
  }
}
EOF
start "$WORK/nodes.pbtxt"
out=$("$EMPIRIC" check "$VFS" 2>&1) && fail "no error: $out"
for text in "nodes/no_dtype.pbtxt: Placeholder needs the attribute dtype" \
    "nodes/extra.pbtxt: Neg has no attribute nope" \
    "nodes/count.pbtxt: NodeDef expected inputs 'float, float' do not match 1 inputs specified" \
    "nodes/output.pbtxt: no output x:1" "library/F/function.pbtxt: ret: no node gone"; do
    case $out in
    *"$text"*) ;;
    *) fail "no '$text' in: $out" ;;
    esac
done
expect "$(printf '%s\n' "$out" | wc -l)" "5" "the count of the lines"
