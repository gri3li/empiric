# src/lib/runtime/

## Purpose

A compiled graph: a `TF_Graph` that TensorFlow checked, and a session on it,
made from a `GraphDef`. The `GraphDef` stays the source of truth; a runtime
follows it.

## Rules

- `Runtime(def, target)` imports the whole `GraphDef`, which checks every node
  by the registry of operations and infers the shapes, and opens a session on
  `target`: `grpc://localhost:<port>` for a server, so the session shares its
  variables, or `""` for one in this process.
- `Extend(node)` adds a node to the running graph with `TF_NewOperation`, and
  the session runs it with no restart. TensorFlow fills the attributes that
  follow from the inputs (`T`, `N`) and the defaults.
- A `TF_Graph` can only grow: a node is not removed or changed. For that, a
  new `Runtime` is made from the changed `GraphDef`. `Complete(node)` gives
  the attributes for a node that replaces another, as `Extend()` would, in a
  scratch graph whose inputs are placeholders of the types and shapes here.
- Every check of ours comes before `TF_NewOperation`: a description is freed
  only by `TF_FinishOperation`, which may add the node. `Has()` tells whether
  a failed `Extend()` left the node in.
- An attribute that the operation does not have is refused, except internal
  ones such as `_class`; TensorFlow itself would only log it.
- In a list of inputs, a list without its size attribute takes the inputs
  left, as in `AddN(x, y, z)`; two such lists are refused.
- `Canonical(name)` gives a node as TensorFlow keeps it, with all its
  attributes.
- Locks are of the code that shares a runtime. A run holds a
  `std::shared_ptr` to it, so a new runtime may replace it meanwhile.
