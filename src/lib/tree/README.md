# src/lib/tree/

## Purpose

The tree of a mount, made from a graph: the entry of a path, with the text of a
file and the names in a directory.

## Rules

- The layout is of [layout/](../layout/README.md); this module gives what is
  there: a node is its `NodeDef` in the text format of protobuf, as a block
  `node { ... }` of `graph.pbtxt`; `graph.pbtxt` the whole `GraphDef`;
  `library/<f>/function.pbtxt` the `FunctionDef` without `node_def`. All of it is of
  `definition/text.h`.
- `nodes/tmp/`, the scope of the temporary nodes, is always there, with no node
  of the graph to keep it, so that the tree itself tells they can be; `nodes/`
  lists it, its nodes or none.
- Nothing is kept: `Resolve()` makes the entry at each request. The caller
  keeps the graph from changing meanwhile.
- No FUSE and no locks: an `Entry` is a mode, a text and names, and a command
  turns it into what it serves.
- A node of the graph starts with the shebang of layout and a blank line,
  and is executable (`0755`), so `./y.pbtxt` runs it; a node of a function is
  not (`0644`) and has no shebang.
- The text of a node and of `graph.pbtxt` is of `definition/text.h`: the comment
  of a node is the lines of `#` above it.
- An entry has an mtime and a ctime: a node its own, of
  [definition/times.h](../definition/README.md); `graph.pbtxt`, the root,
  `nodes/`, `library/`, a function, its file and the scopes the last change
  of the graph
  (`Graph::changed`), as a removal changes them too; `.empiric/`, `resources/`
  the time of the file of the graph at load (`Graph::loaded`). A node of a
  body has its own, as a node of the graph.
- The files of `.empiric/` are the texts that the command gives
  (`Resolve(graph, info, ...)`, `tree::Info`).
- What can be changed is writable: the nodes of the graph and of the bodies,
  their scopes (`0755`), `library/`, a function and its `function.pbtxt`,
  and `graph.pbtxt`. The root is not (`0555`).
- `library/` has a directory for each function, with `function.pbtxt` and
  `nodes/`, even with an empty body.
- `resources/` has a file for each resource that the graph declares
  (`Graph::declarations`), in directories by scope. The file is empty here: its
  value is of the resources, which the command reads at open. A scope wins over a
  resource of its name. All of it is read-only (`0444`, `0555`).
