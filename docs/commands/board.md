# empiric board

Manage TensorBoard on the logdirs of graphs.

- [`board up`](#board-up) — start TensorBoard for a graph
- [`board down`](#board-down) — stop it
- [`board show`](#board-show) — the state of a graph's board
- [`board ls`](#board-ls) — all boards on this machine
- [`board inspect`](#board-inspect) — the tags in a logdir, without a browser

Every graph has a logdir, `<graph>.events/` next to the graph file. empiricd
writes the graph there (the Graphs tab), the graph's summary ops write
scalars, histograms and the rest, and `node run --debug` writes Debugger V2
dumps. See [Concepts](../concepts.md#logdir).

A board is a separate TensorBoard process. It outlives the mount, and empiricd
knows nothing about it. A board is named like a mount, by the target or the
source: since the logdir belongs to the graph, the graph names its board even
when it is not mounted. Boards are found through `/proc`, so a TensorBoard
started by hand counts as a board too.

## board up

```
empiric board up [-l <host:port>] [-f <file>] [-e <level>] [-o <field>]...
                 [--samples <plugin=n>]... [--purge <bool>] [--reload <seconds>]
                 [--title <text>] <target|source>
```

Starts the `tensorboard` found in `PATH` in the background, waits until it
answers, and prints its [status](mount.md#status):

```bash
empiric board up /mnt/graph
empiric board up --field listen /mnt/graph     # http://127.0.0.1:6006
```

| Option | Meaning |
|---|---|
| `-l, --listen <host:port>` | Where TensorBoard listens; `127.0.0.1:6006` by default. Use `0.0.0.0` to reach it from outside a container. See [Addresses](mount.md#addresses). |
| `-f, --log-file <file>` | The log, appended to; `<graph>.logs/tensorboard.log` by default. |
| `-e, --log-level <level>` | What TensorBoard logs: `error`, `warning` (default), `info` or `debug`. |
| `-o, --field <field>` | Print only these status fields. |
| `--samples <plugin=n>` | How many points per tag TensorBoard keeps for a plugin. Its default is 1000 for scalars; `scalars=0` keeps all. |
| `--purge <bool>` | Drop the points after a step when a writer restarts from an earlier step. `true` by default. |
| `--reload <seconds>` | How often TensorBoard rereads the logdir. `5` by default. |
| `--title <text>` | The browser tab title; the graph's file name by default, so boards of several graphs are easy to tell apart. |

If a board already runs on the logdir, it is not started again: it is
printed, with a note. The logdir is created if it does not exist. If
TensorBoard exits during startup, `board up` prints what it wrote and exits
with 1.

The status of a board has four more fields, with the values the board actually
runs with:

```
samples scalars=0
purge   true
reload  5
title   graph.pbtxt
```

## board down

```
empiric board down <target|source>
```

Stops the boards on the graph's logdir and waits for them to exit.

## board show

```
empiric board show [-o <field>]... <target|source>
```

Prints the status of the board on the graph's logdir. `listen` is its URL,
such as `http://127.0.0.1:6006`; `mount` is `-` when the graph is not mounted.
Several boards on one logdir, such as a TensorBoard started by hand beside
another, are separated by an empty line. No board is an error.

## board ls

```
empiric board ls [-o <field>]...
```

Lists all boards on this machine, one per line: the graph of its logdir, or
`-` for a TensorBoard started by hand on a logdir that belongs to no graph
(`--field logdir` shows which).

## board inspect

```
empiric board inspect [-o <field>]... [--run <run>]... [--tag <tag>]... <target|source>
```

Prints the tags in the graph's logdir, read directly from the event files: no
board, no browser, no HTTP. Useful in scripts, and for an agent that needs to
see what a run wrote.

```
$ empiric board inspect /mnt/graph
run      tag    kind     points  steps  from  to    last      min       max       disorder
graph    -      graph    134     133    0     133   -         -         -         1
minutes  price  scalars  1440    1440   0     1439  94598.95  93000.48  95106.81  0
```

| Column | Meaning |
|---|---|
| `run` | the subdirectory of the logdir, `.` for the logdir itself |
| `tag` | the tag name; `-` for the graph |
| `kind` | `scalars`, `histograms`, `images`, `audio`, `tensors` or `graph` |
| `points` | all points in the files, not the sample a board keeps |
| `steps` | distinct steps; a board shows one point per step |
| `from`, `to` | the lowest and highest step |
| `last`, `min`, `max` | for scalars: the last value, and the extremes ignoring NaN |
| `disorder` | points whose step is lower than the previous one: a writer restarted, and a board will drop them |

| Option | Meaning |
|---|---|
| `-o, --field <field>` | Print only these columns, tab-separated, without the header. |
| `--run <run>` | Keep only this run; repeat for more. |
| `--tag <tag>` | Keep only this tag; repeat for more. |

Keeping nothing is an error. Unlike `tensorboard --inspect`, it counts per tag
rather than per kind, shows values, and does not need Python.
