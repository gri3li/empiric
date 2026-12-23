# src/lib/definition/

## Purpose

The definition from [Architecture](../../../docs/architecture.md), that is, what
to compute: a TensorFlow graph as its `GraphDef`, with name indexes, loading
and saving, and the times of the nodes after a change. Nothing here runs a
graph: there is no session.

## Rules

- The `GraphDef` is the graph itself, with no wrapper: the code works with its
  `NodeDef`s and `FunctionDef`s directly. `Graph` holds it together with
  indexes that point into it, so `Graph` is never copied or moved, and every
  change to `def` is followed by `Reindex()`.
- The indexes are sorted by name, so the nodes of a scope (`dense/MatMul` in
  `dense`) are next to each other. A function is indexed by its signature
  name, together with the nodes of its body.
- `Graph::declarations` indexes the resources the graph declares (see
  docs/architecture.md), by `inner::definition::Resource`. If two nodes declare
  the same resource, the first one wins.
- `Load()` reads text if the file name ends in `.pbtxt` and binary otherwise,
  and throws `std::runtime_error`, as `<file>:<line>:<column>: <message>` for
  text. A text file is parsed like `graph.pbtxt`
  (`inner::definition::TextParser`), so the `#` lines above a node become its
  comment. A binary file keeps the comment as the attribute. A binary file that
  is not a `GraphDef`, such as a `saved_model.pb`, is rejected.
- Inputs are written as in the `GraphDef`: `x`, `x:1`, `^x`, and `mul:z:0` in a
  function body, where `x` is an argument (`inner::definition::Input`).
- `Save()` writes in the format `Load()` reads, through a temporary file next
  to the graph and a rename, so the file always holds either the old graph or
  the new one. A saved `.pbtxt` is byte for byte the text of `graph.pbtxt`. The
  graph is saved only after a change: empiricd does not rewrite the file when
  it starts.
- The text of the files is that of `inner::definition::TextFormatter` and
  `TextParser`. A node's times are `inner::definition::Times`; only the graph
  file stores them.
- `Stamp(next, before, now)` sets them after a change, matching nodes by name:
  a node identical except for its times keeps the times from `before`; a
  changed node gets `_mtime` and `_ctime` set to now; a new node gets all
  three; a node that has an `_mtime` but is not in `before` (a renamed node)
  gets only `_ctime`. A node with its own `_mtime`, as set by utimens, keeps
  it. So rewriting the same text changes no times, and writing times by hand
  sets them. Nodes in a function body get times the same way, matched by
  function name and node name: a renamed function counts as new, so its
  nodes, which already have an `_mtime`, keep their times.
- A node without times, as in a graph created elsewhere, gets the time of the
  graph file at `Load()` (`Graph::loaded`), not 1970; nothing is added until
  the node changes, so an unchanged graph is not rewritten.
- The changes of a graph are those of `inner::definition::NodeEditor` and
  `FunctionEditor`, by the rules of `Validator`.
- `Functionalize(def, scope)` (`loop.h`) turns the control flow v1 loops in a
  scope, the `Enter`, `Merge`, `Switch`, `NextIteration` and `Exit` frames of
  `tf.while_loop`, into `While` nodes with one function for the condition and
  one for the body, and any `tf.cond` inside them into an `If`. It uses
  TensorFlow's XLA pass, `FunctionalizeControlFlow`, on a C++ `Graph`. The
  names are TensorFlow's, such as `_functionalize_body_0`; the client renames
  them (`empiric fn mk --from-loop`).
- `Persistent()` returns the graph without its temporary nodes: the graph as
  it is saved, and as TensorBoard shows it.
- Whether TensorFlow accepts a graph is decided by
  `inner::definition::Checked` and `FunctionChecker`.
- Locking is the job of the code that shares a `Graph` or a `Checked` between
  threads, not of this module.
- A command that uses this module links `libtensorflow_framework`, and with
  `inner::definition::Checked` also `libtensorflow_cc`.
