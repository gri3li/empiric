# node run --input x=@file reads a value from a file of .npy or .pb, as --output x=@file
# writes it, and as NumPy and TensorFlow write it; another file is text, as
# before. The tensor must be of the type of x: a run does not convert it.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
# What node run writes, it reads back.
expect_ok "$EMPIRIC" node run nodes/y.pbtxt --input 'x=[1 2 3]' --output "y=@$WORK/y.npy" --output "y:0=@$WORK/y.pb"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/y.npy")" "[4 8 12]" "a .npy of node run"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/y.pb")" "[4 8 12]" "a .pb of node run"
expect_ok "$EMPIRIC" node mk nodes/s.pbtxt Const --attr dtype=string --attr 'value=["a" "bc"]'
expect_ok "$EMPIRIC" node mk nodes/t.pbtxt Placeholder --attr dtype=string
expect_ok "$EMPIRIC" node run nodes/s.pbtxt --output "s=@$WORK/s.pb"
expect_ok "$EMPIRIC" node mk nodes/same.pbtxt Identity --input t
expect "$("$EMPIRIC" node run nodes/same.pbtxt --input "t=@$WORK/s.pb")" '["a" "bc"]' "strings of a .pb"
# What NumPy and TensorFlow write.
python3 -I - "$WORK" <<'PY' 2>/dev/null || fail "python"
import sys
import numpy as np
import tensorflow as tf
work = sys.argv[1]
np.save(f"{work}/m.npy", np.array([[1, 2], [3, 4]], dtype=np.float32))
np.save(f"{work}/d.npy", np.array([1, 2], dtype=np.float64))
np.save(f"{work}/f.npy", np.asfortranarray(np.array([[1, 2], [3, 4]], dtype=np.float32)))
open(f"{work}/five.pb", "wb").write(tf.make_tensor_proto(5.0, dtype=tf.float32).SerializeToString())
open(f"{work}/v.pb", "wb").write(tf.io.serialize_tensor(tf.constant([1.5, 2.5])).numpy())
PY
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/m.npy")" "[[2 4]
 [6 8]]" "a matrix of np.save"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/five.pb")" "10" "a float_val of make_tensor_proto"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/v.pb")" "[3 5]" "a .pb of tf.io.serialize_tensor"
expect_error "--input x: the file has a tensor of double, x takes float" \
    "$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/d.npy"
expect_error "f.npy: a file of NumPy in the order of Fortran; np.ascontiguousarray" \
    "$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/f.npy"
expect_error "nope.npy: No such file or directory" \
    "$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/nope.npy"
# Another file is text, as before.
echo 3 >"$WORK/x.txt"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input "x=@$WORK/x.txt")" "6" "a file of text"
