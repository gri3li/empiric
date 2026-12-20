# src/lib/definition/

## Purpose

The definition of [ARCHITECTURE.md](../../../ARCHITECTURE.md), what to compute:
a graph of TensorFlow as its `GraphDef`, with indexes of names, loading and
saving, the syntax of inputs, the changes that keep its structure right, and
the check of TensorFlow (`check.h`). Nothing here runs a graph: no session.

## Rules

- The `GraphDef` is the graph itself, with no wrapper: the code works with its
  `NodeDef` and `FunctionDef`. `Graph` holds it with indexes that point into
  it, so `Graph` is not copied or moved, and a change of `def` is followed by
  `Reindex()`.
- The indexes are sorted by name, so the nodes of a scope (`dense/MatMul` in
  `dense`) are next to each other. A function is indexed by the name of its
  signature, with the nodes of its body.
- `Graph::declarations` indexes the resources that the graph declares
  (ARCHITECTURE.md), by `ResourceName()`. This is the one link from the
  definition to the resources. Only resources that live on the server until they
  are destroyed are declared, not those of a session:

  | Operations | Name |
  |---|---|
  | `VarHandleOp`, `VariableV2` | `shared_name`, or the name of the node |
  | `HashTableV2`, `MutableHashTableV2`, `MutableHashTableOfTensorsV2` | `shared_name`, or the name of the node with `use_node_name_sharing` |
  | `IteratorV2`, `Iterator` | `shared_name` only |

  Two nodes may declare one resource: the first wins.
- `Load()` reads text if the name ends in `.pbtxt`, binary otherwise, and
  throws `std::runtime_error`: `<file>:<line>:<column>: <message>` for text.
  A text file is read as `graph.pbtxt` (`text.h`), so the lines of `#` above
  a node are its comment. A binary file keeps the comment as the attribute.
  A binary file that is not a `GraphDef`, such as a `saved_model.pb`, is
  refused.
- An input is as in the `GraphDef`: `x`, `x:1`, `^x`, and `mul:z:0` in the body
  of a function, where `x` is an argument. `InputNode()` gives the node or the
  argument, `IsArgument()` tells them apart.
- `Save()` writes as `Load()` reads, through a temporary file next to the
  graph and a rename: the file has the old graph or the new one. A saved
  `.pbtxt` is the text of `graph.pbtxt`, byte for byte. The graph is saved
  only after a change: empiricd does not rewrite the file at its start.
- The text of the files (`text.h`) is the text format of protobuf, laid out
  as by hand: a message goes on one line if the line, with its indent, fits in
  80 columns (`attr { key: "T" value { type: DT_FLOAT } }`); if not, it is
  open, and so are its fields by the same rule. A node is always open, as
  `node { ... }`, in its file as in `graph.pbtxt`. In a graph a blank line
  follows each node, to read it easier. A long string, such as
  `tensor_content`, stays on its line. Fields come in the order of
  TextFormat: by number, and the entries of a map by key.
- A node file is read as `node { ... }`, or as the fields of a `NodeDef`
  alone, as `printf 'op: "NoOp"' > z.pbtxt` writes. A text whose first word is
  `node` is a `GraphDef`, which must have one node and nothing else.
- The text of the files shows the comment of a node, its
  attribute `_comment`, as the lines of `#` above it, and reads it back:
  - in a node, the lines of `#` at the top, after a shebang; a text with none
    keeps a `_comment` written as an attribute;
  - in `graph.pbtxt`, the lines of `#` right above `node {`; a blank line parts
    a comment from the node below it, as for a comment of the whole file,
    which is not kept;
  - other comments are lost, as the text format of protobuf has no place for
    them. So are the comments of the nodes of functions in `graph.pbtxt`,
    which keep `_comment` as an attribute;
  - a text that is not a message throws `std::invalid_argument` with the
    first error of protobuf, `line:column: message`.
  TensorFlow does not check the attributes that start with `_` and keeps them,
  and `resources` does not copy them into its actions.
- The times of a node (`times.h`) are its attributes `_btime`, `_mtime` and
  `_ctime`, ints of nanoseconds since the epoch: when it was made, its text
  last changed, and it last changed, a rename too. They go with the node, and
  only the file of the graph has them: `Save()` writes them
  (`GraphText(def, true)`), while the text of a node and of `graph.pbtxt` in a
  mount leaves them out, as a client does not need them and a run sends none
  to the server.
- `Stamp(next, before, now)` sets them after a change, by name: a node the
  same but for its times keeps those of `before`; one changed gets `_mtime`
  and `_ctime` of now; a new one all three; one with an `_mtime` but not in
  `before`, renamed, only `_ctime`. A node with an `_mtime` of its own, as
  utimens sets, keeps it. So a text written again changes no time, and
  writing the times by hand sets them. The nodes of the body of a function
  have them alike, by the name of the function and of the node: a function
  renamed is new, so its nodes, which have an `_mtime`, keep their times.
  `GraphText()` without times leaves out those of the bodies too.
- A node without times, as in a graph made elsewhere, has the time of the
  file of the graph at `Load()` (`Graph::loaded`), not 1970; nothing is added
  until it changes, so a graph not changed is not written.
- The changes (`edit.h`) each change a `GraphDef` or throw `EditError` with
  a `Fault` and leave it as it was. A change of nodes is in an area, as in
  [layout/](../layout/README.md): the graph, or the body of a function,
  whose inputs are `x` for an argument and `mul:z:0` for a node, and whose
  `ret` and `control_ret` name its nodes as inputs do:
  - `Put()` adds or replaces a node whose inputs are of nodes that exist;
  - `Remove()` refuses a node that is an input of another, or in the `ret`
    (`kInUse`);
  - `Rename()` and `RenameScope()` rewrite the inputs (`x`, `x:1`, `^x`,
    `mul:z:0`), the colocations (`_class: "loc:@x"`) and the `ret` that name
    the nodes.
- A function as a whole: `MakeFunction()` an empty one, `PutFunction()` all
  of it but its body, `RemoveFunction()` one nothing calls (`kInUse`) with no
  body (`kNotEmpty`), `RenameFunction()` with its calls. A function is called
  by a node whose `op` is its name, by a function in an attribute (`body` of
  `While`), and by a gradient. Its name has no `/` and no `.` first
  (`IsValidFunctionName()`): it is one directory of `library/`.
- TensorFlow checks the body of a function only where a node calls it.
  `CheckFunction()` checks one by a call of its own in a scratch graph of the
  library, a placeholder per argument; one whose arguments take their types
  from attributes, or are resources or variants, is checked by its calls
  only. `IsOp()` tells a name of the registry, which no function takes.
- `Functionalize(def, scope)` (`loop.h`) makes the loops of control flow v1 of
  a scope, the frames of `Enter`, `Merge`, `Switch`, `NextIteration` and
  `Exit` of `tf.while_loop`, into `While` nodes with a function for the
  condition and one for the body, and a `tf.cond` in them into an `If`: the
  pass of TensorFlow for XLA, `FunctionalizeControlFlow`, on a C++ `Graph`.
  The names are TensorFlow's, `_functionalize_body_0`; the client renames
  them (`empiric fn mk --from-loop`).
- A node out of `tmp/`, the scope of the temporary nodes
  ([layout/](../layout/README.md)), never takes a temporary one: it would name
  no node once the graph is saved without them. `Put()` and `Check()` refuse
  it with `kInvalid`, `Rename()` and `RenameScope()` with `kInUse`, as a node
  out of `tmp/` takes the one that would move in. So the client tells it
  before it writes, by `CheckPut()`, and empiricd at the write.
- `Persistent()` is a graph without its temporary nodes: the graph as it is
  saved, and as TensorBoard shows it.
- A scope is the names with its prefix: `RenameScope("a", "b")` moves `a/...`
  to `b/...`, and the node `a` itself stays.
- Whether TensorFlow accepts a graph is for `Checked` (`check.h`), a
  `TF_Graph` made from a `GraphDef`:
  - `Checked(def)` imports the whole `GraphDef`, which checks every node by
    the registry of operations and infers the shapes;
  - `Extend(node)` adds a node with `TF_NewOperation`. TensorFlow fills the
    attributes that follow from the inputs (`T`, `N`) and the defaults;
  - a `TF_Graph` can only grow: a node is not removed or changed. For that, a
    new `Checked` is made from the changed `GraphDef`. `Complete(node)` gives
    the attributes for a node that replaces another, as `Extend()` would, in
    a scratch graph whose inputs are placeholders of the types and shapes
    here;
  - `Canonical(name)` gives a node as TensorFlow keeps it, with all its
    attributes;
  - `InputTypes(name)` and `OutputTypes(name)` the types TensorFlow infers,
    a reference over 100.
- `CheckPut(def, node)` checks a node put into a graph as empiricd puts a
  written one, structure first, and returns it completed: for a client, such
  as `empiric node mk` and `ch`, to tell why before it writes. empiricd keeps
  its own `Checked` between changes instead. With a function, a node of its
  body: the whole graph checked and the function by `CheckFunction()`, the
  node returned as it is, as TensorFlow keeps a body as written.
- Every check of ours comes before `TF_NewOperation`: a description is freed
  only by `TF_FinishOperation`, which may add the node. `Has()` tells whether
  a failed `Extend()` left the node in.
- One of them is of the types of the inputs (`CheckTypes()`): an argument of a
  fixed type, an attribute given, or else the first input of an attribute
  sets the type, and an input of another is refused with the names of both,
  `m: inputs disagree on T: p is float, c is int32`, and a line `hint:`: to
  set the `dtype` of a node that has one (a `Const` first, as its type is
  guessed from its value), or to `Cast` the output of another. TensorFlow
  would say it with the whole `OpDef`. In the scratch graph of `Complete()`,
  each placeholder stands for its input, whose name is the one told.
- An attribute that the operation does not have is refused, except internal
  ones such as `_class`; TensorFlow itself would only log it.
- In a list of inputs, a list without its size attribute takes the inputs
  left, as in `AddN(x, y, z)`; two such lists are refused.
- Locks are of the code that shares a `Graph` or a `Checked` between threads,
  not of this module.
- A command with this module links `libtensorflow_framework`, and with
  `check.h` `libtensorflow_cc` too.
