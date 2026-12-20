# src/lib/tree/

## Purpose

The tree of a mount, built from a graph: the entry for a path, with a file's
text and a directory's names.

## Rules

- The layout is defined by [layout/](../layout/README.md); this module provides
  the content: a node is its `NodeDef` in the protobuf text format, like a
  `node { ... }` block of `graph.pbtxt`; `graph.pbtxt` is the whole `GraphDef`;
  `library/<f>/function.pbtxt` is the `FunctionDef` without `node_def`. All
  text comes from `definition/text.h`.
- `nodes/tmp/`, the scope for temporary nodes, always exists, even with no
  graph node to keep it, so the tree itself shows that temporary nodes are
  possible; `nodes/` lists it whether it has nodes or not.
- Nothing is cached: `Resolve()` builds the entry on every request. The caller
  makes sure the graph does not change in the meantime.
- No FUSE and no locks: an `Entry` is a mode, a text and a list of names, and
  a command turns it into whatever it serves.
- A graph node file starts with the shebang from layout and a blank line, and
  is executable (`0755`), so `./y.pbtxt` runs it; a function node file is not
  executable (`0644`) and has no shebang.
- The text of a node and of `graph.pbtxt` comes from `definition/text.h`: a
  node's comment is the `#` lines above it.
- Each entry has an mtime and a ctime. A node has its own, from
  [definition/times.h](../definition/README.md). `graph.pbtxt`, the root,
  `nodes/`, `library/`, a function, its file and the scopes have the time of
  the last change to the graph (`Graph::changed`), since a removal changes them
  too. `.empiric/` and `resources/` have the time of the graph file at load
  (`Graph::loaded`). A body node has its own times, like a graph node.
- The files in `.empiric/` contain the texts the command provides
  (`Resolve(graph, info, ...)`, `tree::Info`).
- Whatever can be changed is writable: the nodes of the graph and of the
  bodies, their scopes (`0755`), `library/`, a function and its
  `function.pbtxt`, and `graph.pbtxt`. The root is not (`0555`).
- `library/` has a directory for each function, with `function.pbtxt` and
  `nodes/`, even when the body is empty.
- `resources/` has a file for each resource the graph declares
  (`Graph::declarations`), in directories by scope. The file is empty here:
  its value belongs to the resources, which the command reads on open. When a
  scope and a resource share a name, the scope wins. Everything here is
  read-only (`0444`, `0555`).
