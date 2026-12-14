# src/cmd/empiric/

## Purpose

The client of a mount of [empiricd](../empiricd/README.md): what files alone do
not give.

## Subfolders

- `commands/` — the commands, a header per command.

## Rules

- `empiric inputs [-r] <node>...` prints the files of the inputs of a node, one
  per line, so that `cat $(empiric inputs nodes/y.pbtxt)` works. `-r` gives the
  inputs of the inputs too. Each file is printed once.
- A relative path gives relative paths, from the current directory; an
  absolute one gives absolute paths.
- It reads the files of the mount only: no connection to empiricd. A node file
  is read as empiricd reads it, by `definition::ParseNode()`. The root of
  the mount, and the address of its server, are of
  [src/lib/client/](../../lib/client/README.md).
- `empiric run <node> [-i name=value]... [-o name]...` runs a node of `nodes/`
  on the server of the mount, as the run of ARCHITECTURE.md: it reads one
  version of `graph.pbtxt`, opens its own session at the address in `server`, and
  prints the outputs of the node, then those of `-o`. One output alone is
  its value; more are `<name>:<n> = <value>`. A node with no outputs runs
  and prints nothing.
- A node file starts with `#!/usr/bin/env -S empiric run`, so `./y.pbtxt -i x=3`
  is `empiric run ./y.pbtxt -i x=3`; empiric must be in `PATH`.
- Names are as the inputs of a `NodeDef`: `x` is all the outputs of `x`
  (`x:0` for `-i`), `x:1` one, `^x` runs `x` and prints nothing.
- A value of `-i` is text of [src/lib/tensor/](../../lib/tensor/README.md),
  of the type of the output it feeds: `x=3`, `x=1,2,3`, `x='[[1 2] [3 4]]'`,
  `x=@file`, `x=@-` for stdin. In zsh, brackets need quotes.
- An error of TensorFlow, such as a placeholder with no value, exits 1; a
  wrong name or value exits 2, as a wrong command line.
- `kill` stops the process, and the server stops its step: the connection
  of gRPC closes, and the server cancels the call and its step, with
  `Step ... cancelled` in the log of empiricd (`test/run-kill.test.sh`).
- The session is another matter: the server of TensorFlow keeps a session
  until its client closes it, and collects none of a client that is gone
  (`GrpcServer` makes its master with `session_gc_seconds` 0). So on
  `SIGINT`, `SIGTERM` or `SIGHUP` (Ctrl+C, `kill`, the close of a terminal)
  the run closes its session, then dies of the signal, with the exit code of
  the shell: 130, 143, 129. A second signal ends it at once, if the server
  does not answer. A thread waits for these signals, blocked in the others,
  TensorFlow's too (`test/run-signal-closes.test.sh`).
- `SIGKILL` or a crash leaves the session and its graph on the server until
  empiricd stops, as `kill -9` leaves a lock file.
- An input `x`, `x:1` or `^x` is the node `x`. In the body of a function,
  `mul:z:0` is the node `mul`, and an argument has no file: it is left out.
- The names and paths are of [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/definition/](../../lib/definition/README.md), as in empiricd.
- `main.cc` is the router: it builds the tree of commands, one call per node,
  parses the command line and turns errors into exit codes: 0 done, 1 an
  error of a command (a file that is not a node), 2 a wrong command line.
- One command per header in `commands/`: `empiric_<group>_<command>.h` with one
  function `Empiric<Group><Command>(CLI::App& group)` that adds the command and
  its callback, where the work is done; `empiric inputs` is `empiric_inputs.h`
  with `EmpiricInputs()`. A group is `empiric_<group>.h`, which prints its help
  without a command, as `empiric.h` does for `empiric` itself.
- What only one command uses is in the namespace of the command, such as
  `empiric::inputs`; what a second command needs goes to
  [src/lib/](../../lib/README.md).
- The values of the options of a command live in `std::shared_ptr`s that its
  callback holds, so they live as long as the command. Options for every
  command, when there are some, will be a `Context` of `empiric.h`, filled by
  `Empiric()` and passed to each command.
- A command throws on an error; it prints nothing to stderr itself.
