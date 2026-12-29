# src/cmd/empiric/

## Purpose

The client of an [empiricd](../empiricd/README.md) mount: what files alone do
not provide. Each command, its options and output, is documented for users in
[docs/commands/](../../../docs/commands/README.md); this file holds the rules
for developing them.

A directory per group of commands in `handlers/`, a header per command, so the
path is the command.

```
main.cc router.h     the program: the command line and its commands
unit_client.h        a command line run by the unit tests, with no mount
handlers/main/       empiric itself, and check
handlers/node/ fn/ mount/ board/ op/ tensor/    the groups
inner/process/       programs in the background and their status
inner/node/          the nodes of a mounted graph
inner/attr/          the attributes of a node from short text
inner/client/        a mount as a client finds and reads it
inner/graph/         what is wrong with a graph, and a part of it
```

## Rules

### Code

The rules of the code are in [src/](../../README.md), those of a program and
its command line in [src/cmd/](../README.md).

- A handler is `handlers/<group>/<command>.h`, one function named as the file,
  which adds the command to its parent and returns it: `node::Run()` in
  `node/run.h`. `main.h` of a group has `Main()`, which adds the group.
- A handler holds the options and the callback. The callback puts its objects
  together, then does the work; the values of options live in
  `std::shared_ptr`s it holds.
- A command throws on error, and `router.cc` turns it into a message and an exit
  code: 1 for an error of a command, 2 for an invalid command line, name or
  value. A command that has told all throws `CLI::RuntimeError` with its code.
- `cli` is short for `empiric::cmd::empiric::handlers` in `router.cc`.
- A test of a command runs its command line by `UnitClient`: what it prints, its
  exit code and what it changes. What runs on a server, and one whole run a
  command, is of [tests/](../../../tests/README.md).

### Commands

- `empiric` does what files and the usual tools cannot: understand what a graph
  means, or run it.
- A command reads the files of the mount and takes names and paths from
  `layout` and `definition` of [src/inner/](../../inner/README.md), as empiricd does.
- A command that changes the graph checks the change on one snapshot of
  the graph, `.empiric/graph.pb`: it refuses what is wrong in itself, and tells in a note what the
  change breaks, not what was broken before.
- Groups are ordered by what they work on: `node`, `fn`, `mount`, `board`, then
  `op` and `tensor`, which need no mount. A group called alone prints its help.
- `show`, `mk`, `ch` and `rm` of the root are those of `node`, added by the
  same function.
- `check`, of the whole graph, is of the root only.
- A new command comes with its section in
  [docs/commands/](../../../docs/commands/README.md).

### Output

- One object is shown as its fields, names in a column, then its sections, each
  under a heading, `-` for an empty one. A table has its columns two spaces
  apart, like `docker ps`.
- `--field` prints values only, tab-separated, a line an object, for scripts.
- Colors follow the roles of [Colorizer](../../inner/text/colorizer.h) and add
  nothing but color. Output for scripts and commands to copy are plain.
- A note goes through `inner::log::Logger::Note()`.
- A relative path in gives relative paths out, an absolute one absolute paths.

### Mounts and boards

- `mount up` has the arguments, defaults and `--help` lines of empiricd, and
  starts the empiricd next to `empiric`. It and `board up` log at `warning` by
  default.
- A mount or a board is named by its target or its source, and what exists is
  read from `/proc`.
- `up` is idempotent; `down` of what is not up is an error.

### Runs

- On SIGINT, SIGTERM or SIGHUP `node run` closes its session, which the server
  would otherwise keep, then dies of the signal; a second signal ends it at
  once. One thread waits for these signals, the others block them.
- `--debug` and `--stat` add their ops to the run's own copy of the graph, so
  the graph stays as it is.
