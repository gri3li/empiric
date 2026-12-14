# Architecture

How tfvfs is built, and why. This is the target the code moves to: the table
[Now and target](#now-and-target) says what is done.

## Two sources of truth

tfvfs keeps two kinds of facts, and each kind has one owner.

- **Schema**: what to compute. The nodes, their inputs and attributes. The
  owner is the `GraphDef` in the file of `--graph`.
- **Data**: what the values are now. Variables, lookup tables, iterators,
  queues. The owner is the resource manager of the TensorFlow server of the
  mount.

Unlike the schema of a database, this schema does not own its data: an edit of
the schema never migrates or deletes data. See [the rules](#the-rules).

```mermaid
flowchart TB
    person([a person: ls, cat, echo, rm, mv])
    runs([runs: tfvfs run, ./node.pbtxt, other clients])

    subgraph tfvfsd["tfvfsd: one process"]
        fs["file system (FUSE)<br/>nodes/ functions/ graph.pbtxt | resources/"]
        schema["<b>schema</b><br/>GraphDef + indexes<br/>Commit(): edit, check, save"]
        data["<b>data</b><br/>no copy, no cache<br/>Read(), Destroy()"]
        subgraph server["TensorFlow server, grpc://localhost:port"]
            rm[("resource manager")]
        end
    end

    file[("file of --graph")]

    person -->|files| fs
    fs -->|"nodes/, functions/, graph.pbtxt"| schema
    fs -->|"resources/"| data
    schema <-->|load, save| file
    schema -.->|"declares resources by name<br/>(one way)"| data
    data -->|small graph per action| rm
    runs -->|"own session,<br/>snapshot of graph.pbtxt"| rm
    runs -->|read graph.pbtxt| fs
```

The two halves differ in everything, so they are apart in the code too:

| | schema | data |
|---|---|---|
| owner | `GraphDef`, file of `--graph` | resource manager of the server |
| who writes | a person, through files | runs, step by step |
| how often | seldom | all the time |
| after a restart | kept | lost |
| a change | one `Commit()` | a step of a run; `rm resources/x` |

## The rules

1. **Schema.** Only `Commit()` changes the `GraphDef`: a structural edit of a
   copy, the check of TensorFlow, the save, then the swap under the lock. A
   refusal changes nothing.
2. **Data.** tfvfsd keeps no copy of the data: every read goes to the server.
   Runs change the data; tfvfsd only reads it and, when asked, destroys a
   resource.
3. **They do not touch each other.** An edit of the schema never changes the
   data. `rm nodes/w.pbtxt` removes the node, the value of `w` stays.
   `rm resources/w` removes the value, the node stays.
4. **One link, one way.** The schema *declares* resources: a node with the
   attribute `shared_name` names one, with its type and shape. This is one
   function of the schema. The data knows nothing of the schema.
5. **A run is a process.** `tfvfs run` reads `graph.pbtxt` once, opens its own
   session on the server and runs there. `ps` shows it, `kill` stops it.
   tfvfsd does not run graphs and does not see runs.

When the two disagree, such as a variable whose shape in the schema is not the
shape of its value, TensorFlow reports it at the run. To start the value anew:
`rm resources/w`, then run the initializer.

## Lifetimes of data

| Lifetime | Where it lives | It ends | Examples | In `resources/` |
|---|---|---|---|---|
| step | the container of a step | at the end of a step | `TensorArray`, `Stack` | no |
| session | the kernel of an operation | when the run ends | a resource without `shared_name`, an anonymous iterator, the generator of `RandomUniform` | no |
| server | the resource manager | at `rm` or a restart | variables, tables and iterators with `shared_name`; queues | yes; queues not yet |

A run is a new session, so data of the session starts anew at each run: a
seeded `RandomUniform` gives the same numbers every time.

A dataset is schema, not data: its nodes are values made at each step. Its
iterator is data, and it keeps the pipeline it was made with: an edit of the
dataset reaches it only at the next `MakeIterator`, as a running process keeps
its old binary.

## The flows

**An edit.** `echo ... > nodes/z.pbtxt`: the write is kept in the handle of
the file; at close, `Commit()` puts the node into a copy of the `GraphDef`,
TensorFlow checks it, the file of `--graph` is saved, and the new graph takes
the place of the old one.

**A run.** `./y.pbtxt -i x=3`: the kernel starts `tfvfs run ./y.pbtxt -i x=3`
by the shebang. The client finds the root of the mount, reads `graph.pbtxt`
once and the address in the file `server`, and runs `y` on the server. A change of the graph meanwhile does not
reach it: it has its own copy.

**Data.** `cat resources/w`: tfvfsd finds `w` among the resources the schema
declares, builds a small graph for it (`VarHandleOp` → `ReadVariableOp`) and
runs it on the server. `rm resources/w` runs `DestroyResourceOp`. The text of
a tensor is of `tensor/`, the same as `tfvfs run` prints.

## Modules

```mermaid
flowchart BT
    tf["tf<br/>C API: status, server"]
    tensor["tensor<br/>tensor ↔ text"]
    schema["schema<br/>GraphDef, edits, load, save,<br/>check by TensorFlow, declared resources"]
    data["data<br/>read, destroy a resource"]
    layout["layout<br/>path ↔ name"]
    tree["tree<br/>the tree of a mount"]
    tfvfsd["cmd/tfvfsd<br/>FUSE, schema store, data access"]
    tfvfs["cmd/tfvfs<br/>inputs, run"]

    schema --> tf
    data --> tf
    data --> tensor
    tree --> schema
    tree --> layout
    tfvfsd --> tree
    tfvfsd --> schema
    tfvfsd --> data
    tfvfs --> schema
    tfvfs --> layout
    tfvfs --> tensor
```

An arrow is "uses". There is no arrow between `schema` and `data`: the daemon
joins them, by the names the schema declares.

- `schema` checks a graph with a `TF_Graph` only: no session.
- `data` builds a small graph per action and runs it in a session on the
  server; it does not need the graph of the schema.
- If TensorFlow refuses the schema, it is read-only, and `resources/` works
  all the same.

## Now and target

| | Now | Target |
|---|---|---|
| schema | done: `lib/schema`, `cmd/tfvfsd/schema.cc` | |
| check | done: `schema::Checked`, a `TF_Graph`, no session | |
| data | done: variables, tables and iterators in `lib/data` and `resources/`; no `data.cc` in tfvfsd, which keeps only the address of the server | queues, if needed |
| tensor as text | done, both ways: `lib/tensor` | |
| run | done: `tfvfs run`, the shebang in node files, the file `server` at the root | stop a step on the server when its run is killed |
| read of a file | a resource: one value per open; a node or `graph.pbtxt`: made anew per piece, so a change between pieces mixes two versions | one text per open |

The steps, each checked with `tool/compare.sh`:

1. Rename: `graph/` → `schema/`, `model.cc` → `schema.cc`.
2. `runtime/` → the check in `schema/`, with no session.
3. `tensor/`, `data/` for variables, `resources/` in `layout` and `tree`.
4. Tables and iterators in `data/`.
5. `tfvfs run`.

## Not done on purpose

- **A file system of its own for `resources/`.** One mount serves both: one
  daemon, one address.
- **One interface for both sources.** They share a name, not a behavior: one
  has `Commit()` and a file, the other neither.
- **A cache of the data.** It would be a second owner.
- **Runs in tfvfsd.** The daemon is the mechanism; how to run and what to
  print is the client's.
