# src/lib/client/

## Purpose

What a client of an empiricd mount can learn from the files alone: the root
of the mount, the node of a file, the graph, the server address. Used by the
commands of [empiric](../../cmd/empiric/README.md).

## Rules

- No connection to empiricd: only the files of the mount.
- The root of a mount is the nearest parent directory that contains
  `.empiric/` (`Locate()`), the way git finds `.git/`. Only a mount has this
  marker, while `graph.pbtxt` and `nodes/` may belong to a copy or to an
  unrelated project. What a path inside the mount means is defined by
  [layout/](../layout/README.md).
- `LocateFunction()` accepts a function by path, `library/f`, or by name in
  the mount that contains the current directory (its nearest root).
- `LocateNodes()` also accepts a directory of nodes, `nodes/` or a scope, for
  a command that works on all the nodes in it.
- The server address is the content of the mount's `.empiric/server` file,
  such as `grpc://127.0.0.1:1561` (`Server()`); the TensorBoard events
  directory is the content of `.empiric/logdir` (`Logdir()`).
- `ReadGraph()` reads `graph.pbtxt` once, so a command that needs several
  nodes sees one consistent version of the graph. It parses the file the way
  empiricd writes it ([definition/text.h](../definition/README.md)), so each
  node keeps its comment in the `_comment` attribute.
- `Display()` prints a path the way the user gave it: relative to the current
  directory, or absolute.
- `WriteNode()` writes a node file the way `cp` does and reports an error from
  `close()`, which is where empiricd refuses a change.
- Errors throw `std::runtime_error` naming the file.
