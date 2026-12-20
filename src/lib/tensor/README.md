# src/lib/tensor/

## Purpose

A tensor as text, in one format for all that empiric shows and reads: a value
in `resources/`, the inputs and outputs of `empiric node run`; and a tensor in
a file, `.npy` or `.pb`, for `node run -o x=@file`.

## Rules

- `Text(tensor)` gives a scalar as `6`, a vector as `[1 2 3]`, and more
  dimensions as nested brackets, a line of a matrix under the one above it,
  as NumPy prints:

  ```
  [[1 2]
   [3 4]]
  ```

- A number is the shortest text that reads back as the same number
  (`std::to_chars`): `1` for `1.0`, `0.1` for `0.1f`. A bool is `true` or
  `false`. A string is in double quotes, with `\"`, `\\`, `\n`, `\t` and
  `\xNN` for a byte that is not printable.
- The text ends with a line feed, as a file of text does.
- `Rows(tensor)` gives each slice along the first dimension on one line,
  without a line feed: `[1 2]` and `[3 4]` for a matrix, the elements for a
  vector. For the lines of a table, a key and its value.
- A type it cannot show, such as `DT_HALF` or `DT_RESOURCE`, throws
  `tf::Error` that names the type.
- `Parse(text, type)` reads what `Text()` writes, and commas too: `3`,
  `1,2,3`, `[1 2 3]`, `[[1,2],[3,4]]`. The brackets give the shape; commas
  without brackets give a vector. A string is in double quotes, or alone
  and not in brackets the text as it is. A bool is `true`, `false`, `1` or
  `0`. A bad text throws `std::invalid_argument`, with where it is.
- A tensor in a file (`file.h`), by the extension: `Npy()`, the format of
  NumPy 1.0, a header of 64 bytes or more with its type, little-endian, and
  shape, in the order of C, then the elements as they are; `Proto()`, a
  `TensorProto` in the binary format, the elements in `tensor_content`, or in
  `string_val` for strings, as `SerializeTensor` writes it. `Save()` writes
  either; `.npy` of a string, or of a type NumPy has not, as `bfloat16`,
  throws `std::invalid_argument` that names `.pb`. Neither needs more than
  the C API and the protos of TensorFlow.
- `Load()` reads them back, as `FromNpy()` or `FromProto()`: a `.npy` of
  versions 1 to 3, little-endian or of one byte, in the order of C, as
  `np.save` writes it; a `TensorProto` with its elements in `tensor_content`,
  in `string_val`, or in `float_val`, `double_val`, `int_val`, `int64_val` or
  `bool_val`, one for all too, as `tf.make_tensor_proto` writes a small one.
  Another, or a size that is not of its shape, throws `std::invalid_argument`
  with why: the order of Fortran names `np.ascontiguousarray`.
- A command with this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
