# Command reference

empiric has two programs:

- `empiricd` — the daemon. It mounts a graph as a file system and runs a
  TensorFlow server for it. You rarely start it by hand: `empiric mount up`
  does it for you.
- `empiric` — the client. It does what plain files and the usual tools
  (`ls`, `cat`, `grep`, `find`, `rm`, `mv`) cannot: it understands what a
  graph means, checks edits before writing them, and runs nodes.

Every command prints its own help with `--help`, and that help is always up to
date. This reference explains the behavior behind the options.

## Commands

| Group | What it works on | Commands |
|---|---|---|
| [`empiric node`](node.md) | node files, such as `nodes/y.pbtxt` | `show`, `mk`, `ch`, `rm`, `run` |
| [`empiric fn`](fn.md) | functions in `library/` | `ls`, `show`, `mk`, `ch`, `mv`, `rm` |
| [`empiric mount`](mount.md) | mounts: a graph at a directory, with its server | `up`, `down`, `show`, `ls` |
| [`empiric board`](board.md) | TensorBoard on the logdir of a graph | `up`, `down`, `show`, `ls`, `inspect` |
| [`empiric op`](op.md) | the TensorFlow op reference; no mount needed | `ls`, `show` |
| [`empiric tensor`](tensor.md) | tensors in `.npy` and `.pb` files; no mount needed | `diff` |
| [`empiric check`](check.md) | the whole graph of a mount: all that is wrong with it | — |
| [`empiricd`](empiricd.md) | the daemon itself | — |

The most used commands are also available at the root, the way `docker run`
is `docker container run`: `empiric show`, `empiric mk`, `empiric ch` and
`empiric rm` are the same as `empiric node show`, `mk`, `ch` and `rm`, with
the same options and output.

## Options of every command

| Option | Meaning |
|---|---|
| `-h, --help` | Print the help of the command and exit. |
| `-V, --version` | Print the versions of TensorFlow and empiric and exit. |
| `-v, --verbose` | Print more messages: `-v` adds warnings, `-vv` info (what is being done), `-vvv` debug. Errors are always printed. |
| `--color[=<when>]` | Color the output: `auto` (the default: on a terminal, unless `NO_COLOR` is set or `TERM` is `dumb`), `always` (also when given without a value) or `never`. |

`-v` and `--color` can be given before or after the command:
`empiric -v node run ...` and `empiric node run -v ...` are the same.

Output meant for scripts (`--field`, `ls`, `--raw`, `--dry-run` lists) is never
colored. Colors only highlight: removing them leaves the same text.

## Conventions

**Paths.** Commands that work on a mount take paths of files inside it, such
as `nodes/y.pbtxt` or `library/f/nodes/mul.pbtxt`. A command finds the root of
the mount itself, the way git finds `.git/`. A relative path in, relative
paths out; an absolute path in, absolute paths out.

**Mounts and boards are named by target or source.** `/mnt/graph` (where it
is mounted) and `graph.pbtxt` (the graph file) name the same mount, as in
`umount(8)`. Commands never guess from the current directory.

**Checked before written.** Commands that change the graph (`node mk`, `ch`,
`rm`, all of `fn`) first apply the change to a snapshot of the graph, check what
it touches, and explain what does not fit, often with a `hint:`. What is wrong in
itself is refused, the rest is a note, and the change is written. A plain write
to a file can only fail with an errno such as `Invalid argument`. `-n`
(`--dry-run`) prints the result and writes nothing.

**`--field` for scripts.** Commands that print an object accept
`--field <field>`: it
prints only the values of those fields, separated by tabs, one line per
object. Several fields are given as `--field a,b` or `--field a --field b`.

**Idempotent `up`.** `mount up` and `board up` bring something to a state,
like `docker compose up`: if it is already up, it is left as it is and
printed, with exit code 0. `down` of something that is not up is an error, so
a typo does not pass silently.

## Messages and exit codes

Messages go to stderr, prefixed with their source:

```
empiric: run y on grpc://127.0.0.1:1561
empiric error: run: ...
hint: --input x=<float>
empiric note: c is int32, guessed from the value
tensorflow warning: ...
```

A `hint:` line says what to do next. A `note` is not a problem, just
something worth knowing.

| Code | Meaning |
|---|---|
| 0 | Success. |
| 1 | The command failed: TensorFlow refused a change, a run failed, `check` found a problem, a mount is busy, and so on. |
| 2 | Invalid command line: an unknown option, a missing argument, an invalid value. |
| 129, 130, 143 | `node run` was stopped by SIGHUP, SIGINT or SIGTERM (it closes its session first). |

`tensor diff` exits as `cmp` does instead: 1 when the tensors differ, 2 for
any trouble. See [`tensor diff`](tensor.md#tensor-diff).
