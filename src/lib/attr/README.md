# src/lib/attr/

## Purpose

The attributes of a node from short text, as a command line gives them:
`T=float`, `shape='[? 3]'`, `value='[1 2]'`. For `empiric node mk` and
`empiric node set`.

## Rules

- A value is read by the type of the attribute in the `OpDef` of the op, from
  the registry of TensorFlow (`OpDefOf()`); an attribute the op has not is an
  error that names those it has.
- An op TensorFlow does not know throws `std::runtime_error`, not
  `std::invalid_argument`: it is a refused node, exit 1, not a wrong command
  line. Its `hint:` names up to 5 ops of `SimilarOps()`, by the edit distance
  of their names in lower case (`matmul` gives `MatMul`), or else those that
  have the name in them; internal ops, `_Send` and the like, are left out.
- A tensor is text of [tensor/](../tensor/README.md), of the type of `dtype`;
  without `dtype`, of a type guessed as Python does, which sets `dtype` too.
  Its values go into `int_val`, `float_val`..., so the file stays readable.
- What the short forms do not cover is an `AttrValue` in braces, in the text
  format.
- `Inferred()` names the attributes TensorFlow infers from the inputs, such
  as `T` and `N` of `AddN`, so that a change of the inputs can drop them.
- An error of a value throws `std::invalid_argument`, `"<name>: why"`.
