# src/lib/layout/

## Purpose

The layout of the tree of a mount: what a path means, and the path of a node.
For the daemon and the client alike.

## Rules

- The layout:

  ```
  graph.pbtxt                  the whole GraphDef
  nodes/<scope>/<name>.pbtxt   the node <scope>/<name>
  nodes/<scope>/.keep.pbtxt    the NoOp that mkdir makes, so the scope exists
  functions/<f>.pbtxt          the function f, without its body
  functions/<f>/...            the nodes of its body, as in nodes/
  ```

- A directory is a scope, as TensorBoard groups nodes, and nothing else. A
  node and a scope may have one name: `dense.pbtxt` and `dense/`.
- A node is a file that ends in `.pbtxt` (`IsNodeFile()`), a hidden one too.
  A directory is a scope as long as some node is in it: an empty one is kept
  by the `NoOp` `<scope>/.keep` (`kKeep`).
- Only the text of paths: whether a node, a scope or a function exists is for
  the code that has the graph. `Parse()` gives none only for a path outside
  the layout.
- A scope named `<something>.pbtxt` cannot be shown: its directory would look
  like a node.
