# empiric op

The reference for TensorFlow ops, as built into empiric. It needs no mount, and
it reads the same op registry that checks the graph, so what it shows is what
empiricd accepts. `--op-library <path>` adds the ops of a library of
[custom ops](../concepts.md#custom-ops), and may be repeated.

- [`op ls`](#op-ls) — list the ops
- [`op show`](#op-show) — one op: signature, attributes, an example

The output is meant for pipes, so the commands have no filters of their own:
use `grep`.

## op ls

```
empiric op ls [-a] [-k] [--op-library <path>]...
```

Lists the ops, one per line, sorted by name: `name<TAB>summary`.

```bash
empiric op ls | grep -i matmul
empiric op ls | cut -f1          # names only
```

| Option | Meaning |
|---|---|
| `--op-library <path>` | List the ops of a library of custom ops too. |
| `-a, --all` | Also list internal ops, whose names start with `_`, such as `_Send`. |
| `-k, --kernel` | List only the ops an empiricd server can run: those with a CPU kernel (not `PyFunc`, which needs Python). |

Few ops have a summary: TensorFlow keeps the texts in its `api_def` files,
which its Python package does not ship.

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
