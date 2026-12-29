# Architecture

How empiric works, and why: the ideas and the boundaries. The code is described
where it is, starting from [CONTRIBUTING.md](../CONTRIBUTING.md).

## Two sources of truth

empiric keeps two kinds of facts, and each kind has exactly one owner.

- **Definition**: what to compute, as written. The nodes, their inputs and
  attributes, the values of constants. It is owned by the `GraphDef`
  (TensorFlow's graph definition) in the graph file, the `source` of empiricd.
- **Resources**: what runs have created and currently hold. Variables, lookup
  tables, iterators, queues. They are owned by the resource manager of the
  mount's TensorFlow server.

Unlike a database schema, the definition does not own the resources: editing
the definition never migrates or deletes a resource. See
[the rules](#the-rules).

```mermaid
flowchart TB
    person([a person: ls, cat, echo, rm, mv])
    runs([runs: empiric node run, ./node.pbtxt, other clients])
    edits([edits: empiric node mk, ch, rm;<br/>empiric fn mk, ch, rm])
    board([board: TensorBoard, http://127.0.0.1:6006])

    subgraph empiricd["empiricd: one process"]
        fs["file system (FUSE)<br/>nodes/ library/ | resources/ | .empiric/"]
        definition["<b>definition</b><br/>GraphDef + indexes<br/>commit: edit, complete, save"]
        resources["<b>resources</b><br/>no copy, no cache<br/>read, destroy"]
        subgraph server["TensorFlow server, grpc://127.0.0.1:1561"]
            rm[("resource manager")]
        end
    end

    file[("graph file, source of empiricd")]
    logdir[("graph.events/ next to it:<br/>the logdir, TensorBoard events,<br/>Debugger V2 dumps")]

    person -->|files| fs
    edits -->|"check on a snapshot,<br/>then files"| fs
    fs -->|"nodes/, library/"| definition
    fs -->|"resources/"| resources
    definition <-->|load, save| file
    definition -.->|"declares resources by name<br/>(one way)"| resources
    resources -->|small graph per action| rm
    runs -->|"own session,<br/>snapshot of the graph"| rm
    runs -->|"read .empiric/graph.pb,<br/>.empiric/server"| fs
    definition -->|"the graph, on load and save;<br/>flock: one empiricd per graph"| logdir
    rm -->|"summary ops of a run;<br/>debug ops of --debug, flushed every second"| logdir
    runs -->|"--debug: the graph of the run,<br/>tfdbg_events.*.empiric"| logdir
    board -->|"graph.pbtxt → graph.events/"| logdir
```

The two halves differ in every respect, so they are kept apart in the code
too:

| | definition | resources |
|---|---|---|
| owner | `GraphDef`, the graph file | the server's resource manager |
| who writes | a person, through files | runs, step by step |
| how often | rarely | all the time |
| after a restart | kept | lost |
| a change | one commit | a step of a run; `rm resources/x` |

The TensorBoard events in the logdir are neither: they are a view, written by
both and owned by neither. empiricd writes the graph there, just as it shows it
in `.empiric/graph.pb`; the summary ops of a run write the rest on the server. The
Debugger V2 dumps of a run with `--debug` are a view too: the client writes
the graph of its run, and its debug ops on the server write the tensors, all
in the root of the logdir, where the plugin reads them. The logdir is a
directory on disk, not in the mount, so the events outlive the mount.

The logdir belongs to the graph, not to the mount. It is always
`<graph>.events/` next to the graph file, with no option to change it, so the
graph alone identifies it, mounted or not. The mount exposes it in
`.empiric/logdir` for clients. The logs of empiricd and TensorBoard also
belong to the graph and go to `<graph>.logs/` by default; `--log-file` puts
them elsewhere, since nothing else depends on where a log is.

## The rules

1. **Definition.** Only a commit changes the `GraphDef`: a structural edit of
   a copy, filling in the attributes that inputs tell, setting the node times,
   saving, and then swapping in the copy under the lock. The graph file is the
   truth: a change of it by another program is read anew. A commit refuses only
   what is wrong in a written node itself, and then changes nothing. Whether the
   nodes fit together is not its matter: a run finds that out for its part of the
   graph, and `empiric check` for all of it.
2. **Resources.** empiricd keeps no copy of a resource: every read goes to the
   server. Runs change resources; empiricd only reads them and, on request,
   destroys one.
3. **They do not touch each other.** Editing the definition never changes a
   resource. `rm nodes/w.pbtxt` removes the node, but the value of `w` stays.
   `rm resources/w` removes the value, but the node stays.
4. **One link, in one direction.** The definition *declares* resources: a node
   with the `shared_name` attribute names one, along with its type and shape.
   This is a function of the definition. Resources know nothing about the
   definition.
5. **A run is a process.** `empiric node run` reads the graph once, opens
   its own session on the server and runs there. `ps` shows it and `kill`
   stops it. empiricd does not run graphs and does not see runs.

When the two disagree, for example when a variable's shape in the definition
differs from the shape of its value, TensorFlow reports it during the run. To
reset the value: `rm resources/w`, then run the initializer.

## Resource lifetimes

| Lifetime | Where it lives | When it ends | Examples | In `resources/` |
|---|---|---|---|---|
| step | the step container | at the end of the step | `TensorArray`, `Stack` | no |
| session | the op kernel | when the run ends | a resource without `shared_name`, an anonymous iterator, the generator of `RandomUniform` | no |
| server | the resource manager | on `rm` or a restart | variables, tables and iterators with `shared_name`; queues | yes; queues not yet |

Each run is a new session, so session resources start fresh on every run: a
seeded `RandomUniform` returns the same numbers every time.

A dataset is part of the definition, not a resource: its nodes are values
produced at each step. Its iterator is a resource, and it keeps the pipeline
it was created with: an edit of the dataset reaches the iterator only at the
next `MakeIterator`, just as a running process keeps its old binary.

## The flows

**An edit.** `echo ... > nodes/z.pbtxt`: the written data is kept in the file
handle. On close, a commit puts the node into a copy of the `GraphDef` and checks it by
itself, fills in the attributes that inputs tell, the graph file is saved, and the
new graph replaces the old one.

**An edit by a command.** A write can only return an errno, such as `Invalid
argument`; empiricd logs the reason. So `empiric node mk`, `ch`, `rm` and
`empiric fn mk`, `ch`, `rm` read the whole graph once, from `.empiric/graph.pb`, apply the edit to
that snapshot, compare what is wrong with the graph before and after it, and
explain what the edit breaks, often with a `hint:`. So what was broken elsewhere
does not matter. What does not fit is a note, and the edit is written, as a file,
and goes through the commit like any other. An edit that is wrong in itself is
refused.

**A function.** `library/<f>/` is a function in the graph's library:
`function.pbtxt` holds its `FunctionDef` without the body, and `nodes/` holds
the body, one file per node, as in the graph's `nodes/`. A body is written the
same way as the graph: with files, `mkdir`, `rmdir` and `mv`, or with the
commands. In a body, an input is `x` for an argument, `mul:z:0` for an output,
and `^mul` for a control input. TensorFlow checks a body only when it is
called, so `empiric check`, and the commands that change a function, check it with
a call of its own, on placeholders. `empiric fn mk --from`
turns a scope into a function and puts a call in its place. It changes the graph
file itself, in a single rename (`client::SourceEditor`), and empiricd reads the
file anew: written a node at a time, each a save of the graph, a loop of 500 nodes
took a minute. `empiric fn mk --from-loop` turns a control flow v1 loop, as
built by `tf.while_loop`, into a `While` with one function for the body and
one for the condition. It uses TensorFlow's XLA pass for this, and the client then renames the result to our
names.

**Node times.** The times that `stat` tells are in memory (`graph::NodeTimes`),
not in the definition: in the graph file they took a third of its size and a
quarter of the lines of each `git diff`. After a commit, or a change of the file by
another program, each node is compared to its previous version, by its name and
that of its function; one that is new or differs gets the time of now. The rest
have the time that the graph file had at the start. `touch` sets a time and saves
nothing. The time is not that of each `stat`: an editor would take that for a
change of the file on the disk. A function and its files have the time of the last
change to the graph.

**The graph for TensorBoard.** On load and after each save, empiricd writes
the graph as an event to `<logdir>/graph/`, the `graph` run in TensorBoard. Like `.empiric/graph.pb`, it is a view of the definition: the graph
file remains the truth, and a failure to write the event is only a warning.
The other events, scalars and histograms, come from runs: the graph's summary
ops write them on the server.

**A change of the graph file by another program.** Every commit is saved at once,
so empiricd holds nothing that is not in the file, and when the file changes it
reads it anew, with no merge. It remembers the inode, the size and the
modification time of the file it saved or read (`source::Stamp`) and compares
them before each read of the tree and each commit; a file that has changed is
read once it stays the same for 50 ms. A save looks once more right before the
rename, and does the edit again on the new graph if the file has changed. The file
is not locked: the locks of Linux hold only for programs that ask for them, and
`git` does not.

**One graph, one mount.** Each mount is an empiricd process with its own copy
of the graph, so two mounts of the same graph that save at the same instant would
lose each other's edits, and each would have resources of its own. This differs from a disk mounted twice, which the
kernel serves with a single superblock. So a graph can be mounted only once:
`mount up` refuses a second mount, and empiricd holds a `flock` on the graph's
logdir until it exits. A copy of the graph is a separate graph, with its own
logdir.

**A run.** `./y.pbtxt --input x=3`: the kernel starts
`empiric node run ./y.pbtxt --input x=3` through the shebang. The client finds
the root of the mount, reads the graph once, from `.empiric/graph.pb`, and the address from
`.empiric/server`, takes the part of the graph that `y` needs, fills in the
attributes that inputs tell, such as `T`, and runs `y` on the server. TensorFlow
checks only that part, so a broken node elsewhere does not matter. Changes to the
graph made in the meantime do not affect it: it has its own copy. A TensorFlow error is reduced
to its message and followed by a `hint:` derived from the
snapshot: the `--input` for each placeholder the run needs, with its type and
shape, or the node that initializes a variable that has no value yet.

**A run with --debug.** This is for TensorBoard's Debugger V2. After the
import, the client adds debug ops to its own copy of the graph: a summary of
each output of the nodes it runs then an op that writes it,
named `empiric_debug/...`, as targets of the run. They run on
the server and write to the root of the logdir, the only place the plugin
reads. The graph of the run belongs to the client, so the client writes it
there too, in a file set of its own, which is the main one, because the reader
takes graphs only from the first file set. A single run ID per logdir ties
together the file sets of all clients and servers of the graph. TensorFlow's
writer buffers the traces, so empiricd flushes it every second.
the graph does not change.

**The reference.** `empiric op` reads the op registry of the TensorFlow build
that empiric links against: no mount and no server needed. `.empiric/ops/` shows
the registry of empiricd, the libraries of custom ops included, in the same
text. It is the registry that checks the definition, so what both report is
exactly what a commit accepts.

**A resource.** `cat resources/w`: empiricd finds `w` among the resources
declared by the definition, builds a small graph for it (`VarHandleOp` →
`ReadVariableOp`) and runs it on the server. `rm resources/w` runs
`DestroyResourceOp`. The text of a tensor is the same as `empiric
node run` prints.

## Decisions

- **One mount serves both sources**, the definition and the resources: one
  daemon, one address. They stay apart in the code, as they share a name and
  not a behavior.
- **Runs belong to the client.** empiricd is the mechanism; how to run and what
  to print is up to `empiric node run`, and what a run adds to the graph, such
  as debug ops, goes into its own copy.
- **TensorBoard is a separate process.** It outlives a mount, can show many
  logdirs and fails on its own. The link goes one way, graph → board, by path.
- **`/proc` tells what is running**, mounts and boards, so there is no state of
  its own, such as a pid file, to go stale.
- **A graph has one logdir and one mount**, both found from its path. So a
  mount or a board is named by its target or its source, as in `umount(8)`.
- **The system tools set the manners.** A busy mount stays, as with
  `umount(8)`; `up` is idempotent, like `docker compose up`, so a script can
  run it again; `down` of what is not up is an error, so a typo does not pass
  silently.
- **An address is never changed silently.** A port in use is an error, so a
  restart gets the same address. The default is loopback, as a client of the
  server can run any op: see [Security](security.md).

What a user sees of each is in [Concepts](concepts.md) and
[Commands](commands/README.md).

## Where it is in the code

| Idea | Classes |
|---|---|
| the definition with its indexes | `graph::Graph`, `graph::Store`; `inner::source::Loader` and `Saver` for its file |
| a commit, and the graph file read anew | `graph::Committer`, with `inner::definition::NodeChecker` for a node by itself, `Completer` for the attributes and `graph::NodeTimes` for the node times |
| an edit, the same for empiricd and a client | `inner::definition::NodeEditor`, `FunctionEditor`, `Validator` |
| the files of a mount | `files::TreeReader` and `TreeBuilder` to read, `files::Committer` for what is written |
| the ops of a mount | `files::OpStore`, with `inner::op::DetailsFormatter` for the text |
| resources | `resources::Reader`, `resources::Remover` |
| a mount, found by a client | `client::Locator`, `client::Reader` |
| a run | `handlers::node::Runner`, with `graph::PartExtractor` for the part it needs and `inner::definition::Completer` for the attributes |
| what is wrong with a graph, and what an edit breaks | `cmd::empiric::inner::graph::Checker`, `EditChecker` |
| what is running | `inner::mounts::Registry` |

`graph`, `files` and `resources` are packages of
[empiricd](../src/cmd/empiricd/README.md), `client` and `handlers::node` are of
[empiric](../src/cmd/empiric/README.md), `inner` is
[src/inner/](../src/inner/README.md).

## Plans

- Temporary functions, gradients of the library, queues in `resources/`.
- `--debug`: the `full-tensor` mode, once TensorBoard no longer deadlocks on
  it, and control flow loops.
- A published `runtime` image of the two programs.
