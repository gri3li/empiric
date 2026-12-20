# src/lib/client/

## Purpose

What a client of a mount of empiricd needs from the files alone: the root of
the mount, the node of a file, the graph, the address of the server. For the
commands of [empiric](../../cmd/empiric/README.md).

## Rules

- No connection to empiricd: only the files of the mount.
- The root of a mount is the nearest directory above a file with
  `.empiric/` (`Locate()`), as git finds `.git/`: one sign that only a
  mount has, where `graph.pbtxt` and `nodes/` may be of a copy or of a
  project of its own; what a path means there is of
  [layout/](../layout/README.md).
- `LocateFunction()` takes a function by its path, `library/f`, or by its
  name in the mount of the current directory, the nearest root above it.
- `LocateNodes()` takes a directory of nodes too, `nodes/` or a scope, for a
  command that works on all the nodes in it.
- The address of the server is the text of the file `.empiric/server` of
  the mount, such as `grpc://127.0.0.1:1561` (`Server()`); the directory of
  the events of TensorBoard, that of `.empiric/logdir` (`Logdir()`).
- `ReadGraph()` reads `graph.pbtxt` once: a command that needs more than one
  node sees one version of the graph. It reads it as empiricd writes it
  ([definition/text.h](../definition/README.md)), so a node has its comment,
  its attribute `_comment`.
- `Display()` prints a path as the user gave the node: relative to the
  current directory, or absolute.
- `WriteNode()` writes a node file as `cp` does and tells of an error of
  `close()`, where empiricd refuses a change.
- An error throws `std::runtime_error` that names the file.
