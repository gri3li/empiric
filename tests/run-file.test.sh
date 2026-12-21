# node run --output x=@file writes an output to a file instead of printing it, by its
# extension: .npy for NumPy, .pb for a TensorProto, as SerializeTensor writes
# it. An output of the node itself to a file is not printed either. A file
# takes one output; a string has no .npy.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[1 2 3]' --output "y=@$WORK/y.npy")" "" \
    "the node to a file: nothing printed"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[1 2 3]' --output "w:0=@$WORK/w.pb" --output "y=@$WORK/y.pb")" "" \
    "two outputs to files"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[[1 2] [3 4]]' --output "w=@$WORK/w.npy")" "[[2 4]
 [6 8]]" "the node printed, w to a file, printed alone"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input 'x=[[1 2] [3 4]]' --output "y=@$WORK/m.npy")" "" "a matrix"
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Const --attr dtype=string --attr 'value=["a" "bc"]'
expect_ok "$EMPIRIC" node run nodes/s.pbtxt --output "s=@$WORK/s.pb"
expect_error 's:0: a tensor of string in .npy: its elements have no one size; .pb keeps it' \
    "$EMPIRIC" node run nodes/s.pbtxt --output "s=@$WORK/s.npy"
expect_error "--output y=@$WORK/y.txt: a file of .npy or .pb" \
    "$EMPIRIC" node run nodes/y.pbtxt --input x=1 --output "y=@$WORK/y.txt"
expect_ok "$EMPIRIC" node mk nodes/u.pbtxt Unique --input s
expect_error "--output u=@$WORK/u.npy: a file takes one output; u has 2, such as u:0=@$WORK/u.npy" \
    "$EMPIRIC" node run nodes/y.pbtxt --input x=1 --output "u=@$WORK/u.npy"
# What NumPy and TensorFlow read back.
out=$(python3 -I - "$WORK" <<'PY' 2>/dev/null
import sys
import numpy as np
import tensorflow as tf
from tensorflow.core.framework import tensor_pb2
work = sys.argv[1]
def pb(name):
    proto = tensor_pb2.TensorProto()
    proto.ParseFromString(open(f"{work}/{name}", "rb").read())
    return tf.make_ndarray(proto)
y = np.load(f"{work}/y.npy")
print("y.npy", y.dtype, y.shape, y.tolist())
m = np.load(f"{work}/m.npy")
print("m.npy", m.dtype, m.shape, m.tolist())
print("y.pb", pb("y.pb").dtype, pb("y.pb").tolist())
w = tf.io.parse_tensor(open(f"{work}/w.pb", "rb").read(), tf.float32)
print("w.pb", w.numpy().tolist())
print("s.pb", pb("s.pb").tolist())
PY
)
expect "$out" "y.npy float32 (3,) [2.0, 4.0, 6.0]
m.npy float32 (2, 2) [[2.0, 4.0], [6.0, 8.0]]
y.pb float32 [2.0, 4.0, 6.0]
w.pb 2.0
s.pb [b'a', b'bc']" "what NumPy and TensorFlow read"
# One output to two files: both are written.
expect_ok "$EMPIRIC" node run nodes/y.pbtxt --input x=2 --output "y=@$WORK/two.npy" --output "y:0=@$WORK/two.pb"
[ -s "$WORK/two.npy" ] && [ -s "$WORK/two.pb" ] || fail "one output to two files: $(ls "$WORK")"
