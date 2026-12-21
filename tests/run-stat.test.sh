# node run --stat prints a sum of each output in place of its value, made on
# the server by a probe: numerics by default, the least, the greatest and the
# mean but NaN, and the counts of NaN and Inf; or a mode of the probes, as
# full-health or shape. An output to a file is written, not summed; one the
# mode does not take, as a string, says so. no-tensor sums nothing up.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[1 2 nan]' --stat)" \
    "y:0  type float  shape [3]  size 3  min 2  max 4  mean 3  nan 1  inf 0" "numerics by default"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[[1 2] [3 4]]' --stat=shape)" \
    "y:0  type float  shape [2 2]  size 4" "shape"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[-1 0 inf]' --stat=full-health)" \
    "y:0  type float  rank 1  size 3  -inf 0  +inf 1  nan 0  negative 1  zero 1  positive 0" \
    "full-health: negative, zero and positive of the finite values"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3 --output w --stat)" \
    "y:0  type float  shape []  size 1  min 6  max 6  mean 6  nan 0  inf 0
w:0  type float  shape []  size 1  min 2  max 2  mean 2  nan 0  inf 0" "a line an output"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3 --output "y=@$WORK/y.npy" --output w --stat=shape)" \
    "w:0  type float  shape []  size 1" "an output to a file is written, not summed"
[ -s "$WORK/y.npy" ] || fail "no y.npy with --stat"
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Const --attr dtype=string --attr 'value=["a" "bc"]'
expect "$("$EMPIRIC" node run nodes/s.pbtxt --stat)" "s:0  type string  no sum of numerics" \
    "a string: no sum"
expect_error "no-tensor: not a mode, such as curt-health, concise-health, full-health, shape, numerics" \
    "$EMPIRIC" node run nodes/y.pbtxt --input x=3 --stat=no-tensor
esc=$(printf '\033')
expect "$("$EMPIRIC" node run --color nodes/y.pbtxt --input x=3 --stat=shape)" \
    "y:0  type $esc[94mfloat$esc[0m  shape $esc[94m[]$esc[0m  size $esc[94m1$esc[0m" \
    "--color: the values painted"
