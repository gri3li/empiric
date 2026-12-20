# src/lib/layout/

## Purpose

The layout of the tree of a mount: what a path means, and the path of a node.
For the daemon and the client alike.

## Rules

- The layout:

  ```
  graph.pbtxt                  the whole GraphDef
  .empiric/server              the address of the server: grpc://localhost:<port>
  .empiric/logdir              the directory of the events of TensorBoard
  nodes/<scope>/<name>.pbtxt   the node <scope>/<name>
  nodes/<scope>/.keep.pbtxt    the NoOp that mkdir makes, so the scope exists
  library/<f>/function.pbtxt   the function f, without its body
  library/<f>/nodes/...        the nodes of its body, as in nodes/
  resources/<scope>/<name>     the value of the resource <scope>/<name>
  ```

- `.empiric/` (`kInfo`) is what the mount is, beside its graph: one value per
  file, so that a client reads it with `cat`. It is hidden, as `.git/`: what
  people look at is the graph.

- The two areas mirror the fields of a `GraphDef`, `node` and `library`, as
  the names of what they hold: `nodes/` the nodes, `library/` the functions.
  A function is a directory as the graph is the root: its file,
  `function.pbtxt` (`kFunctionFile`), and `nodes/`, its body. So `nodes/`
  means one thing wherever it is (`AreaPath()`); a function is at
  `FunctionPath()`. The gradients and the
  `versions` of the graph are in `graph.pbtxt` only; a hidden name in
  `library/` is left for what the library has besides its functions.
- In `nodes/`, a directory is a scope, as TensorBoard groups nodes, and
  nothing else. A
  node and a scope may have one name: `dense.pbtxt` and `dense/`.
- A node is a file that ends in `.pbtxt` (`IsNodeFile()`), a hidden one too.
  A directory is a scope as long as some node is in it: an empty one is kept
  by the `NoOp` `<scope>/.keep` (`kKeep`).
- `nodes/tmp/` is the scope of the temporary nodes (`kTemporary`,
  `IsTemporary()`): a node `tmp/x` lives as long as the mount and is never
  saved. The layout names it only: what that means is of empiricd and of
  [definition/](../definition/README.md).
- Only the text of paths: whether a node, a scope or a function exists is for
  the code that has the graph. `Parse()` gives none only for a path outside
  the layout.
- A scope named `<something>.pbtxt` cannot be shown: its directory would look
  like a node.
- A node file of `nodes/` starts with `kShebang`,
  `#!/usr/bin/env -S empiric node run`: a comment of the text format, and for
  the kernel what runs the file. A first line of `#!` is never the comment of
  a node, so a file with another shebang reads too.
- A resource has no extension, as a file of `/proc`: `cat resources/w`. So
  the text of its path does not tell it from a scope: `Parse()` gives
  `kResources` with the rest of the path, and the code that has the graph
  tells which it is.
