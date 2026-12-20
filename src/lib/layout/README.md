# src/lib/layout/

## Purpose

The layout of a mount's tree: what a path means, and what the path of a node
is. Shared by the daemon and the client.

## Rules

- The layout:

  ```
  graph.pbtxt                  the whole GraphDef
  .empiric/server              the server address: grpc://localhost:<port>
  .empiric/logdir              the TensorBoard events directory
  nodes/<scope>/<name>.pbtxt   the node <scope>/<name>
  nodes/<scope>/.keep.pbtxt    the NoOp that mkdir creates, so the scope exists
  library/<f>/function.pbtxt   the function f, without its body
  library/<f>/nodes/...        the nodes of its body, as in nodes/
  resources/<scope>/<name>     the value of the resource <scope>/<name>
  ```

- `.empiric/` (`kInfo`) describes the mount itself, apart from its graph: one
  value per file, so a client reads it with `cat`. It is hidden, like `.git/`,
  because what people look at is the graph.

- The two areas mirror the `node` and `library` fields of a `GraphDef`, named
  after what they hold: `nodes/` the nodes, `library/` the functions. A
  function is a directory, just as the graph is the root: it has its file,
  `function.pbtxt` (`kFunctionFile`), and `nodes/`, its body. So `nodes/`
  means the same thing wherever it appears (`AreaPath()`); a function lives
  at `FunctionPath()`. The gradients and the graph's `versions` exist only in
  `graph.pbtxt`; hidden names in `library/` are reserved for library contents
  other than functions.
- In `nodes/`, a directory is a scope, the way TensorBoard groups nodes, and
  nothing else. A node and a scope may share a name: `dense.pbtxt` and
  `dense/`.
- A node is a file whose name ends in `.pbtxt` (`IsNodeFile()`), hidden files
  included. A directory is a scope as long as it contains some node: an empty
  one is kept alive by the `NoOp` `<scope>/.keep` (`kKeep`).
- `nodes/tmp/` is the scope for temporary nodes (`kTemporary`,
  `IsTemporary()`): a node `tmp/x` lives as long as the mount and is never
  saved. The layout only names it; what that means is up to empiricd and
  [definition/](../definition/README.md).
- This module works on path text only: whether a node, a scope or a function
  exists is decided by the code that has the graph. `Parse()` returns nothing
  only for a path outside the layout.
- A scope named `<something>.pbtxt` cannot be shown: its directory would look
  like a node.
- A node file in `nodes/` starts with `kShebang`,
  `#!/usr/bin/env -S empiric node run`: a comment for the text format, and the
  program that runs the file for the kernel. A first line starting with `#!`
  is never treated as the node's comment, so a file with a different shebang
  is read too.
- A resource has no extension, like a file in `/proc`: `cat resources/w`. So
  its path text does not distinguish it from a scope: `Parse()` returns
  `kResources` with the rest of the path, and the code that has the graph
  decides which it is.
