# src/cmd/tfvfs/

## Purpose

The client of a mount of [tfvfsd](../tfvfsd/README.md): what files alone do
not give.

## Subfolders

- `commands/` — the commands, a header per command.

## Rules

- `tfvfs inputs [-r] <node>...` prints the files of the inputs of a node, one
  per line, so that `cat $(tfvfs inputs nodes/y.pbtxt)` works. `-r` gives the
  inputs of the inputs too. Each file is printed once.
- A relative path gives relative paths, from the current directory; an
  absolute one gives absolute paths.
- It reads the files of the mount only: no connection to tfvfsd. The root of
  the mount is the nearest directory above the node with `graph.pbtxt` and
  `nodes/`.
- An input `x`, `x:1` or `^x` is the node `x`. In the body of a function,
  `mul:z:0` is the node `mul`, and an argument has no file: it is left out.
- The names and paths are of [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/schema/](../../lib/schema/README.md), as in tfvfsd.
- `main.cc` is the router: it builds the tree of commands, one call per node,
  parses the command line and turns errors into exit codes: 0 done, 1 an
  error of a command (a file that is not a node), 2 a wrong command line.
- One command per header in `commands/`: `tfvfs_<group>_<command>.h` with one
  function `Tfvfs<Group><Command>(CLI::App& group)` that adds the command and
  its callback, where the work is done; `tfvfs inputs` is `tfvfs_inputs.h`
  with `TfvfsInputs()`. A group is `tfvfs_<group>.h`, which prints its help
  without a command, as `tfvfs.h` does for `tfvfs` itself.
- What only one command uses is in the namespace of the command, such as
  `tfvfs::inputs`; what a second command needs goes to
  [src/lib/](../../lib/README.md).
- The values of the options of a command live in `std::shared_ptr`s that its
  callback holds, so they live as long as the command. Options for every
  command, when there are some, will be a `Context` of `tfvfs.h`, filled by
  `Tfvfs()` and passed to each command.
- A command throws on an error; it prints nothing to stderr itself.
