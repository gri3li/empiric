# empiric fn show tells the contract of a function, as op show tells that of
# an op: the summary and description of its signature as its description, and its
# inputs and outputs, each with its type and description, the lines of a long
# one under its first. A function with none shows the arguments and types.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
cd "$VFS"
out=$("$EMPIRIC" fn show library/SquareOf)
expect "$(echo "$out" | sed -n '/^inputs$/,/^$/p')" "$(printf '%s\n' inputs '  x  float')" \
    "the inputs without descriptions"

cat >"$WORK/function.pbtxt" <<'EOF'
signature {
  name: "SquareOf"
  input_arg { name: "x" description: "Число." type: DT_FLOAT }
  output_arg { name: "y" description: "Его квадрат,\nне меньше нуля." type: DT_FLOAT }
  summary: "Квадрат числа."
  description: "Умножает x на себя."
}
ret { key: "y" value: "mul:z:0" }
EOF
expect_ok cp "$WORK/function.pbtxt" library/SquareOf/function.pbtxt
out=$("$EMPIRIC" fn show library/SquareOf)
expect "$(echo "$out" | sed -n 1,7p)" "$(printf '%s\n' 'name         SquareOf' \
    'signature    (x: float) -> y: float' 'file         library/SquareOf/function.pbtxt' \
    'description  Квадрат числа.' '' '             Умножает x на себя.' '')" "the fields"
expect "$("$EMPIRIC" fn show --field description,name library/SquareOf)" \
    "$(printf 'Квадрат числа.\tSquareOf')" "the first line of the description"
expect "$(echo "$out" | sed -n '/^inputs$/,/^$/p')" "$(printf '%s\n' inputs '  x  float  Число.' '')" \
    "the inputs"
expect "$(echo "$out" | sed -n '/^outputs$/,/^$/p')" \
    "$(printf '%s\n' outputs '  y  float  Его квадрат,' '            не меньше нуля.' '')" "the outputs"
cd /
