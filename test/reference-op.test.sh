# empiric reference op tells one op: its signature, attributes, kernels and
# an example of node mk; an unknown one gives the names near it.
. "$(dirname "$0")/lib.sh"
out=$("$EMPIRIC" ref op AddN)
expect "$(echo "$out" | head -1)" "AddN(inputs: N * T) -> sum: T" "the signature of AddN"
echo "$out" | grep -qx '  N  int, >= 1' || fail "no N of AddN: $out"
echo "$out" | grep -q '^kernels: .*CPU' || fail "no kernel for CPU: $out"
echo "$out" | grep -qx '  empiric node mk nodes/addn.pbtxt AddN -i inputs -i ...' ||
    fail "no example: $out"
"$EMPIRIC" ref op Conv2D | grep -qx '  data_format        string, one of "NHWC" "NCHW" = "NHWC"' ||
    fail "no allowed values and default of data_format"
"$EMPIRIC" ref op PyFunc | grep -qx 'kernels: none: a server of empiricd does not run it' ||
    fail "a kernel for PyFunc"
"$EMPIRIC" ref op --raw MatMul | grep -qx 'name: "MatMul"' || fail "no OpDef with --raw"
expect_error "no op matmul in TensorFlow
hint: did you mean MatMul?" "$EMPIRIC" ref op matmul
