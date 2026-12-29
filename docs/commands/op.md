# empiric op

The reference for TensorFlow ops, as built into empiric. It needs no mount, and
it reads the same op registry that checks the graph, so what it shows is what
empiricd accepts. `--op-library <path>` adds the ops of a library of
[custom ops](../concepts.md#custom-ops), and may be repeated.

- [`op show`](#op-show) — one op: signature, attributes, an example

The list of ops is in a mount, a file per op with the text of `op show`:
[`.empiric/ops/`](../concepts.md#the-ops).

## op show

```
empiric op show [--raw] [--op-library <path>]... <Op>
```

Prints one op: its signature, its summary and description if any, its
attributes with their types, allowed values, minimum and default, the devices
it has kernels for, and an [`empiric node mk`](node.md#node-mk) command that
creates a node of it.

```
$ empiric op show AddN
AddN(inputs: N * T) -> sum: T
...
```

| Option | Meaning |
|---|---|
| `--op-library <path>` | Look among the ops of a library of custom ops too. |
| `--raw` | Print its `OpDef` in the protobuf text format instead. |

An unknown op is an error that lists ops with similar names, as in
`node mk`.
