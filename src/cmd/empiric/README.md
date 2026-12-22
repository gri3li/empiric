# src/cmd/empiric/

## Purpose

The client of an [empiricd](../empiricd/README.md) mount: what files alone do
not provide.

What each command does, its options and output, is documented for users in
[docs/commands/](../../../docs/commands/README.md). This file holds the rules
for developing the commands. A change of behavior updates the reference in
the same commit; `tests/docs-commands.test.sh` checks that every command is
there.

## Subfolders

- `commands/` — the commands, one header per command: endpoints only.
- `components/` — the classes behind the commands that only `empiric` needs,
  by the rules of [src/components/](../../components/README.md).

## What belongs in empiric

- A command belongs in `empiric` only if files and the usual tools cannot do the
  job: it has to understand what a graph means, or run it. So there is no
  `empiric node cat` (`cat nodes/y.pbtxt` is enough) and no `empiric node ls`
  (`ls`, `find` and `grep -rl 'op: "Placeholder"' nodes/` do it). What files do
  not tell, such as the type of an output, is a field of `node show --field`,
  which takes the files `find` returns.
- `tensor diff` needs no graph, but the usual tools do not do its job: no
  Unix tool reads a tensor, NumPy does not read the `.pb` files that
  `node run --output` writes, and a comparison a column at a time, with
  tolerances and NaN, is no one-liner. It checks what a run gives, the main
  use of empiric.
- The commands read only the mount's files: there is no connection to
  empiricd. The mount root, the graph and its server address come from
  [src/lib/client/](../../lib/client/README.md).
- Commands that change the graph check the change on one snapshot of
  `graph.pbtxt` with the same check empiricd uses (`definition::CheckPut()`,
  `definition::CheckFunction()`), explain a refusal with a `hint:`, and only
  then write files. If empiricd still refuses the write, the graph changed
  after the check: the command points to the log.
- Names and paths come from [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/definition/](../../lib/definition/README.md), as in empiricd. The
  neighborhood of a node (inputs, consumers, feeds) comes from
  [src/lib/walk/](../../lib/walk/README.md), shared by `node show` and
  `node run`.

## The command tree

- The commands form a tree by what they work on, and the `--help` of each level
  lists the next. A group called without a command prints its help.
- The groups are ordered by what they work on: `node`, `fn`, `mount`, `board`,
  then `op` and `tensor`, which need no mount. The commands of a group are listed under
  `Commands:`.
- The root's `--help` has two blocks, like docker's: `Common Commands:`, then
  `Management Commands:` (the groups). A common command is a command of a
  group that `main.cc` also adds to the root with the same function: `empiric
  show` is `empiric node show`, with the same options, help and result, and
  its errors and `Usage:` show the path it was called with. It has no code of
  its own, so the two can never differ.
- The common commands are those of `empiric node` except `run`: `show`, `mk`,
  `ch`, `rm`, in this order, by frequency of use, the read-only one first and
  the destructive `rm` last; `empiric node --help` uses the same order, after
  `run`. Commands of other groups stay in their groups, since a name at the
  root is taken for every future command.
- `-v` and `--color` belong to the root and can also be given after a command,
  which passes on what it does not recognize (`fallthrough()`).

## Output

- Everything a command shows about one object has one form, in `node show`,
  `fn show` and `op show` alike: first its fields, a name and a value, with
  the names in a column as wide as the longest one plus a space; then its
  sections, each with a heading on its own line, without a colon, `-` for an
  empty one, and a blank line between them. A table, as in `board inspect`,
  has its columns two spaces apart, like `docker ps`.
- A status is the same for `mount show`, `mount up`, `board show` and
  `board up` (`status.h`). The fields of a node and their `--field` are in
  `nodes.h`; the line of `node run --stat` is in `stat.h`.
- `--field <field>` prints only values, tab-separated, one line per object, for
  scripts: a single command instead of a `cut` of a column. Several fields are
  `--field a,b` or `--field a --field b`. An unknown field is a command-line
  error.
- Colors follow roles, from the table in
  [src/lib/style/](../../lib/style/README.md), the same in every command: a
  label stays uncolored, every value is bright blue, `-` is faint, a good
  state is bold green, a bad one bold red, an error red with its `hint:` cyan.
  The trees of `node show` keep their own colors for now. `node run` colors
  nothing: its names are labels and its values data. With the colors removed,
  the text is identical.
- Output for scripts (`--field`, `ls`, `op show --raw`, `--dry-run` lists) and
  commands meant to be copied (the example in `op show`) are never colored.
- A note, such as a mount being up already, goes through `log::Note()`: always
  shown, uncolored, its `hint:` cyan.
- A relative path in gives relative paths out, from the current directory; an
  absolute one gives absolute paths.

## Mounts and boards

- `mount up` mirrors the arguments and options of empiricd, declared again in
  `empiric_mount_up.h` rather than shared: `source target`, and `--listen`
  with the same default, which empiricd checks too.
  `tests/cli-mount-up-options.test.sh` checks that every empiricd option is
  present, with the same `--help` line.
- `--log-level` maps to empiricd's verbosity by name: `error`, `warning`,
  `info`, `debug` are no flag, `-v`, `-vv`, `-vvv`. Its default is `warning`
  for `mount up` and `board up`, not empiricd's `error`: the log gets what goes
  wrong, while the terminal reports the rest. `--verbose` is empiric's own.
- The empiricd that `mount up` starts is the one next to empiric
  (`/proc/self/exe`): `make install` puts them together, so an empiricd from
  `PATH` never runs with an empiric of another version.
- A mount or a board is named by its target or its source, as in umount(8),
  never by the current directory. What exists comes from `/proc`, through
  [src/lib/mounts/](../../lib/mounts/README.md) and
  [src/lib/boards/](../../lib/boards/README.md): no pid files.
- `up` is idempotent, as `docker compose up`; `down` of what is not up is an
  error, as umount(8). `--lazy` has no `-l`, which is `--listen`.
- `board up` passes TensorBoard only the options of one logdir on one address:
  `--samples`, `--purge`, `--reload`, `--title`. They are rarely used, so they
  have long names only and come last in `--help`.

## Runs

- `node run` opens its own session with the C API, which belongs in `lib`
  (the debt in [Architecture](../../../docs/architecture.md#modules)).
- A TensorFlow server never collects the sessions of a client that is gone
  (`GrpcServer` creates its master with `session_gc_seconds` 0). So on
  SIGINT, SIGTERM or SIGHUP the run closes its session, then dies of the
  signal; a second signal ends it at once. One thread waits for these signals,
  and all other threads, TensorFlow's included, keep them blocked
  (`tests/run-signal-closes.test.sh`). `kill` cancels the step on the server
  through the gRPC connection (`tests/run-kill.test.sh`).
- `--debug` and `--stat` add their ops to the run's own copy of the graph,
  through [src/lib/tfdbg/](../../lib/tfdbg/README.md) and
  [src/lib/probe/](../../lib/probe/README.md); `graph.pbtxt` never changes.
- A TensorFlow error exits with 1; an invalid name or value with 2, like an
  invalid command line.

## Code

- `main.cc` is the router: it builds the command tree, one call per command,
  parses the command line and turns errors into exit codes: 0 for success, 1
  for a command error (such as a file that is not a node), 2 for an invalid
  command line. A command that has told all already throws `Exit` (`exit.h`)
  with its own code, which `main.cc` returns without a message:
  `tensor diff` exits with 1 for tensors that differ and 2 for trouble, as
  `cmp` does.
- One command per header in `commands/`: `empiric_<group>_<command>.h` with a
  single function `Empiric<Group><Command>(CLI::App& group)` that adds the
  command and its callback, where the work is done, to the given parent, and
  returns it, so that `main.cc` can also add it to the root and set its group.
  `empiric node show` is `empiric_node_show.h` with `EmpiricNodeShow()`. A
  group is `empiric_<group>.h` with `Empiric<Group>()`, which adds the group
  and returns it for its commands; `empiric.h` is `empiric` itself.
- `commands/` holds only endpoints: a command's options and its callback. A
  small helper that only one command uses, and that does not touch the system
  (`/proc`, sockets, processes), may stay inline in the command's namespace,
  such as `empiric::board_up::Verbosity`. Anything a second command needs, or
  anything that touches the system, moves out:
  - to [src/components/](../../components/README.md), as a class, when it is
    about TensorFlow, the graph, a mount, a board, a process or the system,
    such as `OpRegistry`;
  - to `components/` here, as a class, when it belongs to the `empiric`
    interface only, such as `OpListPrinter`.

  The older code of both kinds is still in [src/lib/](../../lib/README.md) and
  next to `main.cc` (`status.h`, `nodes.h`, `stat.h`), and moves there a class
  at a time.
- A callback first puts its objects together, giving each what it depends on,
  then does the work, as in `empiric_op_ls.h`.
- A command's option values live in `std::shared_ptr`s held by its callback,
  so they live as long as the command. Options shared by every command, when
  there are any, will go in a `Context` in `empiric.h`, filled by `Empiric()`
  and passed to each command.
- A command throws on error; it never prints to stderr itself.
- A new command comes with its section in
  [docs/commands/](../../../docs/commands/README.md).
