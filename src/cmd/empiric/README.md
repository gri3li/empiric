# src/cmd/empiric/

## Purpose

The client of an [empiricd](../empiricd/README.md) mount: what files alone do
not provide. Each command, its options and output, is documented for users in
[docs/commands/](../../../docs/commands/README.md); this file holds the rules
for developing them.

A directory per group of commands, a header per command, so the path is the
command: `node/run.h` is `empiric node run`.

```
main.cc       the router
main/         empiric itself
node/         main.h: the group; show.h, mk.h, ...: its commands
  inner/      the classes only this group uses
fn/ mount/ board/ op/ tensor/    the same
```

The classes several groups use are in
[src/components/](../../components/README.md).

## Rules

### Code

- `main.cc` builds the command tree, one call per command, parses the command
  line and turns errors into exit codes: 0 for success, 1 for a command error,
  2 for an invalid command line, name or value. A command that has told all
  already throws `CLI::RuntimeError` with its own code.
- The namespace follows the path, `inner` left out: the code of `node/` is in
  `empiric::cmd::empiric::node`, and `main.cc` calls `empiric::cmd::empiric`
  `cli`. A name leaves the group to the namespace: `node::Reader`,
  `fn::Maker`, in `node/inner/reader.h` and `fn/inner/maker.h`.
- `<group>/<command>.h` has one function, named as the file, which adds the
  command to its parent and returns it: `node::Run()` in `node/run.h`.
  `<group>/main.h` has `Main()`, which adds the group.
- In `node` and `tensor`, the module of tensors is `::empiric::tensor`, since
  `tensor` alone is the group.
- A command header is an endpoint: options and a callback, with no namespaces,
  functions or types of its own. All other logic is a class, by the rules of
  [src/components/](../../components/README.md).
- A class goes to the `inner/` of its group. No other group includes it: once
  a second group or program needs it, it moves to
  [src/components/](../../components/README.md). A class there includes nothing
  from an `inner/`.
- A callback first puts its objects together, then does the work. The values of
  options live in `std::shared_ptr`s held by the callback.
- A command throws on error; it never prints to stderr itself.

### Commands

- A command belongs in `empiric` only if files and the usual tools cannot do
  the job: it has to understand what a graph means, or run it. So there is no
  `node cat` or `node ls`. `tensor diff` is here because no usual tool reads
  and compares tensors.
- The commands read only the mount's files, with no connection to empiricd
  ([src/lib/client/](../../lib/client/README.md)), and take names and paths
  from [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/definition/](../../lib/definition/README.md), as empiricd does.
- A command that changes the graph checks the change on one snapshot of
  `graph.pbtxt` with the check of empiricd, explains a refusal with a `hint:`,
  and only then writes files.
- A group called without a command prints its help. The groups are ordered by
  what they work on: `node`, `fn`, `mount`, `board`, then `op` and `tensor`,
  which need no mount.
- The common commands of the root, `show`, `mk`, `ch`, `rm`, are those of
  `node`, added by `main.cc` with the same function, so they never differ.
- `-v` and `--color` belong to the root and can follow a command.
- A new command comes with its section in
  [docs/commands/](../../../docs/commands/README.md).

### Output

- What a command shows about one object has one form: first its fields, names
  in a column, then its sections, each under a heading, `-` for an empty one.
  A table has its columns two spaces apart, like `docker ps`.
- `--field` prints only values, tab-separated, a line an object, for scripts.
- Colors follow the roles of [src/lib/style/](../../lib/style/README.md).
  Output for scripts and commands to be copied are never colored. With the
  colors removed, the text is identical.
- A note goes through `log::Note()`.
- A relative path in gives relative paths out, an absolute one absolute paths.

### Mounts and boards

- `mount up` declares the arguments and options of empiricd again, with the
  same defaults and `--help` lines (`tests/cli-mount-up-options.test.sh`), and
  starts the empiricd next to `empiric`, never one from `PATH`.
- Its `--log-level`, and that of `board up`, is `warning` by default.
- A mount or a board is named by its target or its source, never by the current
  directory. What exists comes from `/proc`: no pid files.
- `up` is idempotent; `down` of what is not up is an error.

### Runs

- A TensorFlow server never collects the session of a client that is gone, so
  on SIGINT, SIGTERM or SIGHUP `node run` closes its session, then dies of the
  signal; a second signal ends it at once. One thread waits for these signals,
  all others keep them blocked (`tests/run-signal-closes.test.sh`).
- `--debug` and `--stat` add their ops to the run's own copy of the graph;
  `graph.pbtxt` never changes.
