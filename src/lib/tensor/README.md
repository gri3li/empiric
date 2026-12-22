# src/lib/tensor/

## Purpose

A tensor as text, in one format for everything empiric shows and reads: a
value in `resources/`, the inputs and outputs of `empiric node run`. Also a
tensor in a `.npy` or `.pb` file, for `node run --output x=@file`, and two
tensors compared, for `empiric tensor diff`.

## Rules

- `Text(tensor)` prints a scalar as `6`, a vector as `[1 2 3]`, and higher
  dimensions as nested brackets, with each row of a matrix under the one
  above, as NumPy prints them:

  ```
  [[1 2]
   [3 4]]
  ```

- A number is printed as the shortest text that parses back to the same number
  (`std::to_chars`): `1` for `1.0`, `0.1` for `0.1f`. A bool is `true` or
  `false`. A string is in double quotes, with `\"`, `\\`, `\n`, `\t`, and
  `\xNN` for a non-printable byte.
- The text ends with a newline, like a text file.
- `Rows(tensor)` prints each slice along the first dimension on its own line,
  without a trailing newline: `[1 2]` and `[3 4]` for a matrix, the elements
  for a vector. It is used for table rows, a key and its value.
- A type it cannot print, such as `DT_HALF` or `DT_RESOURCE`, throws a
  `tf::Error` naming the type.
- `Parse(text, type)` reads what `Text()` writes, and accepts commas too: `3`,
  `1,2,3`, `[1 2 3]`, `[[1,2],[3,4]]`. Brackets define the shape; commas without
  brackets make a vector. A string is in double quotes, or, when it stands
  alone outside brackets, taken as is. A bool is `true`, `false`, `1` or `0`.
  Invalid text throws `std::invalid_argument` saying where the error is.
- A tensor in a file (`file.h`), chosen by extension: `Npy()` writes the NumPy
  1.0 format, a header of 64 bytes or more with the type (little-endian) and
  the shape, in C order, followed by the raw elements; `Proto()` writes a
  `TensorProto` in binary format, with the elements in `tensor_content`, or in
  `string_val` for strings, as `SerializeTensor` writes it. `Save()` writes
  either; `.npy` for strings, or for a type NumPy lacks such as `bfloat16`,
  throws `std::invalid_argument` suggesting `.pb`. Neither needs more than
  TensorFlow's C API and protos.
- `Load()` reads them back, through `FromNpy()` or `FromProto()`: a `.npy` of
  versions 1 to 3, little-endian or single-byte, in C order, as `np.save`
  writes it; a `TensorProto` with its elements in `tensor_content`,
  `string_val`, or in `float_val`, `double_val`, `int_val`, `int64_val` or
  `bool_val`, including a single value for all elements, as
  `tf.make_tensor_proto` writes a small tensor. Anything else, or a size that
  does not match the shape, throws `std::invalid_argument` with the reason;
  for Fortran order the message suggests `np.ascontiguousarray`.
- `Compare(a, b, atol, rtol, axis)` (`diff.h`) compares two tensors of one
  shape element by element, as `numpy.isclose(a, b)`: a value is close when
  `|a - b| <= atol + rtol * |b|`, `b` the reference. NaN in both is close, in
  one only it is not and counts in `nan`; an infinity is close to the same
  infinity only. It reports a column at a time, along the last axis for a
  rank of 2 and more, or along `axis`; a vector or a scalar is one column.
  Each value is read as a double, so the types may differ; a string throws
  `std::invalid_argument`, as do shapes that differ and an axis out of the
  rank. For `empiric tensor diff`.
- A command that uses this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
