# empiric op show tells one op: its signature, kernels, attributes and an
# example of node mk; an unknown one gives the names near it.
. "$(dirname "$0")/lib/lib.sh"
out=$("$EMPIRIC" op show AddN)
expect "$(echo "$out" | head -1)" "AddN(inputs: N * T) -> sum: T" "the signature of AddN"
echo "$out" | grep -qx '  N int, >= 1' || fail "no N of AddN: $out"
echo "$out" | grep -q '^kernels .*CPU' || fail "no kernel for CPU: $out"
# The form of node show: the fields, then the parts, a heading on a line of
# its own, a blank line between them.
expect "$(echo "$out" | grep -vx '  .*')" "AddN(inputs: N * T) -> sum: T

$(echo "$out" | grep '^kernels ')

attrs

example" "the fields, then the parts"
echo "$out" | grep -qx '  empiric node mk nodes/addn.pbtxt AddN --input inputs --input ...' ||
    fail "no example: $out"
"$EMPIRIC" op show Conv2D | grep -qx '  data_format       string, one of "NHWC" "NCHW" = "NHWC"' ||
    fail "no allowed values and default of data_format"
"$EMPIRIC" op show PyFunc | grep -qx 'kernels none: a server of empiricd does not run it' ||
    fail "a kernel for PyFunc"
"$EMPIRIC" op show --raw MatMul | grep -qx 'name: "MatMul"' || fail "no OpDef with --raw"
expect "$("$EMPIRIC" op show NoOp | sed -n '/^attrs$/,/^$/p')" "attrs
-" "no attribute: -"
expect_error "no op matmul in TensorFlow
hint: did you mean MatMul?" "$EMPIRIC" op show matmul
