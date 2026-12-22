# empiric tensor

Tensors in files: `.npy`, as NumPy saves them, and `.pb`, a `TensorProto`, as
[`node run --output x=@file`](node.md#node-run) writes them. It needs no
mount.

- [`tensor diff`](#tensor-diff) — compare two tensors, a column at a time

## tensor diff

```
empiric tensor diff [--atol <x>] [--rtol <x>] [--axis <n>] [-a] [-o <field>]... <a.npy|a.pb> <b.npy|b.pb>
```

Compares a tensor with a reference, element by element, the way
`numpy.isclose(a, b)` does: a value is close when
`|a - b| <= atol + rtol * |b|`. It prints the shape, the type, how much
differs, and a line for each column that differs:

```
$ empiric tensor diff out.npy expected.npy
shape   [1000 4]
type    float
differ  2 of 4 columns, 37 of 4000 values; atol 1e-08, rtol 1e-05

column  max     at   mean     rel    differ  nan
1       0.0031  417  2e-05    0.012  35      0
3       5e-06   12   1e-08    4e-05  2       0
```

| Column | Meaning |
|---|---|
| `column` | The index of the column. |
| `max` | The greatest `|a - b|` in the column. |
| `at` | Where `max` is: the index in the other axes, such as the row of a matrix; `-` for no difference. |
| `mean` | The mean `|a - b|`, without the values that are NaN. |
| `rel` | The greatest `|a - b| / |b|`; `inf` where `b` is 0 and `a` is not. |
| `differ` | How many values are not close. |
| `nan` | How many values are NaN in one file only. |

The columns are along the last axis, so for a batch of rows with one feature
each, a column is a feature. A vector or a scalar is one column. `--axis`
picks another axis. Every value is compared as a double, so the two files may
have different types, such as `float` and `double`, but not different
shapes. NaN in both files is close; an infinity is close only to the same
infinity. Strings do not compare.

| Option | Meaning |
|---|---|
| `--atol <x>` | The difference that is close whatever the values; `1e-08` by default, as in NumPy. |
| `--rtol <x>` | The difference that is close, as a share of `|b|`; `1e-05` by default, as in NumPy. |
| `--axis <n>` | The axis of the columns, `-1` the last. |
| `-a, --all` | Print every column, not only those that differ. |
| `-o, --field <field>` | Print only the values of these fields, tab-separated, one line per column, without the header: `column`, `max`, `at`, `mean`, `rel`, `differ`, `nan`. |

It exits the way `cmp` and `diff` do, so a script can test it:

| Code | Meaning |
|---|---|
| 0 | The tensors are close. |
| 1 | They differ. |
| 2 | Trouble: the shapes differ, a file cannot be read, a type does not compare, an invalid command line. |

To check a node against a reference:

```bash
empiric node run nodes/y.pbtxt --input x=@x.npy --output y=@out.npy
empiric tensor diff out.npy expected.npy
```
