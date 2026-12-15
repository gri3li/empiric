# src/lib/attr/

## Purpose

The attributes of a node from short text, as a command line gives them:
`T=float`, `shape='[? 3]'`, `value='[1 2]'`. For `empiric node mk` and
`empiric node set`.

## Rules

- A value is read by the type of the attribute in the `OpDef` of the op, from
  the registry of TensorFlow (`OpDefOf()`); an attribute the op has not is an
  error that names those it has.
- A tensor is text of [tensor/](../tensor/README.md), of the type of `dtype`;
  without `dtype`, of a type guessed as Python does, which sets `dtype` too.
  Its values go into `int_val`, `float_val`..., so the file stays readable.
- What the short forms do not cover is an `AttrValue` in braces, in the text
  format.
- `Inferred()` names the attributes TensorFlow infers from the inputs, such
  as `T` and `N` of `AddN`, so that a change of the inputs can drop them.
- An error throws `std::invalid_argument`, `"<name>: why"`.
