# src/lib/tensor/

## Purpose

A tensor as text, in one format for all that tfvfs shows: a value in
`resources/` now, the result of `tfvfs run` later.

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
- Only text from a tensor for now: a tensor from text comes with the inputs of
  `tfvfs run`.
- A command with this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
