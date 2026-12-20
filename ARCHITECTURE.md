# Architecture

How empiric is built, and why. This is the target the code moves to: the table
[Now and target](#now-and-target) says what is done.

## Two sources of truth

empiric keeps two kinds of facts, and each kind has one owner.

- **Definition**: what to compute, as it is written. The nodes, their inputs
  and attributes, the values of constants. The owner is the `GraphDef`, the
  graph definition of TensorFlow, in the graph file, `source` of empiricd.
- **Resources**: what a run has made, and holds now. Variables, lookup
  tables, iterators, queues. The owner is the resource manager of the
  TensorFlow server of the mount.

Unlike the schema of a database, the definition does not own the resources:
an edit of the definition never migrates or deletes a resource. See
[the rules](#the-rules).

```mermaid
flowchart TB
    person([a person: ls, cat, echo, rm, mv])
    runs([runs: empiric node run, ./node.pbtxt, other clients])
    edits([edits: empiric node mk, ch, rm;<br/>empiric fn mk, ch, mv, rm])
    board([board: TensorBoard, http://127.0.0.1:6006])

    subgraph empiricd["empiricd: one process"]
        fs["file system (FUSE)<br/>nodes/ library/ graph.pbtxt | resources/ | .empiric/"]
        definition["<b>definition</b><br/>GraphDef + indexes<br/>Commit(): edit, check, save"]
        resources["<b>resources</b><br/>no copy, no cache<br/>Read(), Destroy()"]
        subgraph server["TensorFlow server, grpc://127.0.0.1:1561"]
            rm[("resource manager")]
        end
    end

    file[("graph file, source of empiricd")]
    logdir[("graph.events/ next to it:<br/>the logdir, events of TensorBoard,<br/>dumps of Debugger V2")]

    person -->|files| fs
    edits -->|"check on a snapshot,<br/>then files"| fs
    fs -->|"nodes/, library/, graph.pbtxt"| definition
    fs -->|"resources/"| resources
    definition <-->|load, save| file
    definition -.->|"declares resources by name<br/>(one way)"| resources
    resources -->|small graph per action| rm
    runs -->|"own session,<br/>snapshot of graph.pbtxt"| rm
    runs -->|"read graph.pbtxt,<br/>.empiric/server"| fs
    definition -->|"the graph, at load and save;<br/>flock: one empiricd per graph"| logdir
    rm -->|"summary ops of a run;<br/>debug ops of --debug, flushed each second"| logdir
    runs -->|"--debug: the graph of the run,<br/>tfdbg_events.*.empiric"| logdir
    board -->|"graph.pbtxt → graph.events/"| logdir
```

The two halves differ in everything, so they are apart in the code too:

| | definition | resources |
|---|---|---|
| owner | `GraphDef`, the graph file | resource manager of the server |
| who writes | a person, through files | runs, step by step |
| how often | seldom | all the time |
| after a restart | kept | lost |
| a change | one `Commit()` | a step of a run; `rm resources/x` |

The events of TensorBoard in the logdir are neither: they are a view, written
by the two and owned by neither. empiricd writes the graph there, as it writes
`graph.pbtxt`; the summary ops of a run write the rest on the server. The
dumps of Debugger V2 of a run with `--debug` are such a view too: the client
writes the graph of its run, its debug ops on the server write the tensors,
all in the root of the logdir, where the plugin reads them. The
logdir is a directory on disk, not in the mount, so the events outlive it.
It belongs to the graph, not to the mount: `<graph>.events/` next to the
graph file, always, with no option, so a graph names it, mounted or not; the
mount tells it in `.empiric/logdir` for the clients. The logs of empiricd
and of TensorBoard are of the graph too, `<graph>.logs/`, by default:
`--log-file` puts them elsewhere, as a log names nothing.

## The rules

1. **Definition.** Only `Commit()` changes the `GraphDef`: a structural edit of a
   copy, the check of TensorFlow, the times of the nodes, the save, then the
   swap under the lock. A refusal changes nothing. A client may check an edit
   first, on its own snapshot, to tell why; the check of `Commit()` is still
   the one that counts.
2. **Resources.** empiricd keeps no copy of a resource: every read goes to the
   server. Runs change the resources; empiricd only reads them and, when asked,
   destroys one.
3. **They do not touch each other.** An edit of the definition never changes a
   resource. `rm nodes/w.pbtxt` removes the node, the value of `w` stays.
   `rm resources/w` removes the value, the node stays.
4. **One link, one way.** The definition *declares* resources: a node with the
   attribute `shared_name` names one, with its type and shape. This is one
   function of the definition. The resources know nothing of the definition.
5. **A run is a process.** `empiric node run` reads `graph.pbtxt` once, opens
   its own session on the server and runs there. `ps` shows it, `kill` stops it.
   empiricd does not run graphs and does not see runs.

When the two disagree, such as a variable whose shape in the definition is not the
shape of its value, TensorFlow reports it at the run. To start the value anew:
`rm resources/w`, then run the initializer.

## Lifetimes of resources

| Lifetime | Where it lives | It ends | Examples | In `resources/` |
|---|---|---|---|---|
| step | the container of a step | at the end of a step | `TensorArray`, `Stack` | no |
| session | the kernel of an operation | when the run ends | a resource without `shared_name`, an anonymous iterator, the generator of `RandomUniform` | no |
| server | the resource manager | at `rm` or a restart | variables, tables and iterators with `shared_name`; queues | yes; queues not yet |

A run is a new session, so a resource of the session starts anew at each run: a
seeded `RandomUniform` gives the same numbers every time.

A dataset is definition, not a resource: its nodes are values made at each
step. Its iterator is a resource, and it keeps the pipeline it was made with: an edit of the
dataset reaches it only at the next `MakeIterator`, as a running process keeps
its old binary.

## The flows

**An edit.** `echo ... > nodes/z.pbtxt`: the write is kept in the handle of
the file; at close, `Commit()` puts the node into a copy of the `GraphDef`,
TensorFlow checks it, the graph file is saved, and the new graph takes
the place of the old one.

**An edit by a command.** A write can tell only an errno, such as `Invalid
argument`; empiricd logs why. So `empiric node mk`, `ch`, `rm` and
`empiric fn mk`, `ch`, `mv`, `rm` read `graph.pbtxt` once, make the edit on
that snapshot with the same check as `Commit()` (`definition::CheckPut`,
`definition::CheckFunction`), and tell why TensorFlow refuses it, with a
`hint:`. Only an edit that passes is written, as a file, and goes through
`Commit()` as any other. If the graph changed in between, `Commit()` may still
refuse it; the command then points to the log.

**A function.** `library/<f>/` is a function of the library of the graph:
`function.pbtxt`, its `FunctionDef` without the body, and `nodes/`, the body,
one file per node as in `nodes/` of the graph. A body is written as the
graph is: by files, `mkdir`, `rmdir` and `mv`, or by the commands. In a body
an input is `x` for an argument, `mul:z:0` for an output, `^mul` for a
control input. TensorFlow checks a body only at a call, so each change
checks the function by a call of its own, on placeholders
(`definition::CheckFunction`); the attributes TensorFlow infers in a graph,
such as `T`, `attr` sets in a body. `empiric fn mk --from` makes a function
of a scope and puts a call in its place, in one write of `graph.pbtxt`.
`empiric fn mk --from-loop` makes a loop of control flow v1, as
`tf.while_loop` makes it, into a `While` with a function for its body and one
for its condition, by the pass of TensorFlow for XLA
(`definition::Functionalize`), the names made ours by the client.

**The times of a node.** A node keeps its times as attributes, `_btime`,
`_mtime` and `_ctime`: they are definition, saved in the graph file, so they
outlive a restart. `Commit()` sets them by comparing each node with the one
before, without its times; the nodes of a body by the name of the function
and of the node. `touch` sets `_mtime`. The files of the mount show
them as `stat` does; the text of a node and `graph.pbtxt` leave them out.
A function and its files have the time of the last change of the graph.

**The graph for TensorBoard.** At the load and after each save, empiricd
writes the graph as an event to `<logdir>/graph/`, the run `graph` of
TensorBoard (`lib/events`). It is a view of the definition, as `graph.pbtxt`
is: the graph file stays the truth, and an error of the event is only a
warning. The rest of the events, scalars and histograms, are of the runs:
the summary ops of the graph write them on the server.

**One graph, one mount.** Each mount is an empiricd with its own copy of the
graph, so two mounts of one graph would each save their copy and lose the
edits of the other. Unlike a disk mounted twice, which the kernel serves by
one superblock. So a graph is mounted once: `mount up` refuses a second,
and empiricd holds `flock` on the logdir of the graph to its end. A copy of
the graph is a graph of its own, with its own logdir.

**Names.** A mount is named by its target or its source, as in umount(8):
one graph is one mount, so the source is unambiguous. A board is named the
same, and shows the logdir of the graph. No command looks at the current
directory, as the commands of the system do not.

**Up and down.** `up` brings a mount or a board to a state, as
`docker compose up`, so it is up once: the same graph at the same target, or
a board on the same logdir, is left as it is, and printed as by a start,
exit code 0. A script runs it again safely. `down` of what is not up is an
error, as of umount(8): a typo is not silent.

**A mount down.** As umount(8): a busy mount, a process with its current
directory or a file in it, is not stopped; the error lists the processes.
`--lazy` stops it all the same: the mount leaves the tree, those processes
keep a directory of no mount.

**A board.** `empiric board up /mnt/g` starts `tensorboard` on the logdir
of its graph, a process of its own: it outlives the mount, and empiricd
knows nothing of it. The link is one way, graph → board, by the path. What a
board is comes from `/proc`, as what a mount is: no pid file to go stale.

**The files of a mount.** What the mount is, beside its graph, is in the hidden
`.empiric/`, one value per file, read with `cat`: `server`, the address of
its server, and `logdir`. A client finds the root of a mount as git finds
`.git/`: the nearest directory above with `.empiric/`. A copy of
`graph.pbtxt` and `nodes/` is not a mount.

**The addresses.** A mount and a board each listen at one address, given by
`--listen` in one syntax (`lib/endpoint`): `<host>:<port>`, `<host>` or
`:<port>`, the rest by default, `127.0.0.1:1561` for the server of a mount
and `127.0.0.1:6006` for a board. The loopback by default: a client of the
server can run any op, files included, so all the interfaces
(`--listen 0.0.0.0`) are only when asked, as from out of a container. A port
in use is an error before anything starts, with the process that holds it
and a free port in its `hint:`; the address is never changed in silence, so a
restart gets the same. A client does not keep the address: it reads it in
`.empiric/server`.

**A run.** `./y.pbtxt --input x=3`: the kernel starts
`empiric node run ./y.pbtxt --input x=3` by the shebang. The client finds the root of the mount, reads `graph.pbtxt`
once and the address in the file `.empiric/server`, and runs `y` on the server. A change of the graph meanwhile does not
reach it: it has its own copy. An error of TensorFlow is cleaned to its
message (`tf::Clean`) and followed by a `hint:` from the snapshot: the
`--input` of each placeholder the run needs, with its type and shape, or the
node that sets a variable with no value yet.

**A run with --debug.** For Debugger V2 of TensorBoard. The client adds
debug ops to its own graph of the run, after the import: a summary of each
output of the nodes it runs (`lib/probe`), then an op that writes it, named
`empiric_debug/...`, as targets of the run (`lib/tfdbg`). They run on the
server and write to the root of the logdir, the one place the plugin reads.
The graph of the run is the client's, so it writes it there too, in a file
set of its own, the main one: the reader takes graphs only from the first
set. One id of run per logdir joins the sets of all the clients and servers
of the graph. The writer of TensorFlow keeps the traces in a buffer, so
empiricd flushes it each second. `graph.pbtxt` does not change.

**The reference.** `empiric op` reads the registry of ops of the
TensorFlow that empiric links: no mount, no server. It is the same registry
that checks the definition, so what it tells is what `Commit()` accepts.

**A resource.** `cat resources/w`: empiricd finds `w` among the resources the definition
declares, builds a small graph for it (`VarHandleOp` → `ReadVariableOp`) and
runs it on the server. `rm resources/w` runs `DestroyResourceOp`. The text of
a tensor is of `tensor/`, the same as `empiric node run` prints.

## Modules

```mermaid
flowchart TB
    subgraph external["external"]
        tensorflow["TensorFlow<br/>C API, C++ of tf2xla,<br/>protobuf, absl"]
        fuse["libfuse3"]
        cli["CLI11"]
    end

    subgraph lib["lib"]
        tf["tf<br/>status, server"]
        tensor["tensor<br/>tensor ↔ text, .npy, .pb"]
        attr["attr<br/>attributes from text,<br/>the registry of ops,<br/>inference in bodies"]
        events["events<br/>the graph for TensorBoard"]
        probe["probe<br/>a sum of a tensor<br/>on the server"]
        tfdbg["tfdbg<br/>Debugger V2: debug ops,<br/>graphs, flush"]
        definition["definition<br/>GraphDef, edits, functions, loops,<br/>load, save, check, times,<br/>declared resources"]
        resources["resources<br/>read, destroy a resource"]
        layout["layout<br/>path ↔ name"]
        tree["tree<br/>the tree of a mount"]
        walk["walk<br/>inputs, consumers, feeds<br/>of a node"]
        client["client<br/>the root of a mount,<br/>.empiric/ server, logdir"]
        mounts["mounts<br/>the mounts of empiricd:<br/>by target or source, logdir, busy"]
        boards["boards<br/>the boards of TensorBoard:<br/>by target or source, listen"]
        endpoint["endpoint<br/>--listen, a port in use,<br/>a server that answers"]
        spawn["spawn<br/>a program in the background,<br/>its log"]
        log["log<br/>messages, -v"]
        style["style<br/>--color: roles, their colors"]
        version["version<br/>--version"]
        cli11["cli11<br/>--help"]
    end

    subgraph cmd["cmd"]
        empiricd["empiricd<br/>FUSE, definition store,<br/>resource access"]
        empiric["empiric<br/>common: show, mk, ch, rm<br/>node: run, show, mk, ch, rm<br/>fn: ls, show, mk, ch, mv, rm<br/>mount: up, down, show, ls<br/>board: up, down, show, ls, inspect<br/>op: ls, show"]
    end

    tf --> tensorflow
    tensor --> tf
    definition --> tf
    definition --> tensorflow
    definition --> layout
    attr --> tf
    attr --> tensorflow
    attr --> tensor
    attr --> definition
    events --> definition
    events --> tensorflow
    tfdbg --> tf
    tfdbg --> probe
    probe --> tf
    tfdbg --> definition
    resources --> tf
    resources --> tensor
    version --> tensorflow
    log --> tensorflow
    log --> style
    cli11 --> cli
    tree --> definition
    tree --> layout
    walk --> definition
    walk --> attr
    client --> layout
    client --> definition
    boards --> mounts
    spawn --> mounts

    empiricd --> tree
    empiricd --> definition
    empiricd --> events
    empiricd --> tfdbg
    empiricd --> resources
    empiricd --> fuse
    empiricd --> mounts
    empiricd --> endpoint
    empiricd --> log & version & cli11
    empiric --> definition
    empiric --> attr
    empiric --> client
    empiric --> mounts
    empiric --> boards
    empiric --> endpoint
    empiric --> spawn
    empiric --> tensor
    empiric --> tfdbg
    empiric --> probe
    empiric --> walk
    empiric --> events
    empiric --> log & style & version & cli11
    empiric -.->|"session: to move to lib"| tensorflow
```

An arrow is "uses". The scopes are the folders: `cmd` is `src/cmd/`, the
programs; `lib` is `src/lib/`, the modules; `external` is what is not ours.
A module that calls the C API through `tf` has no arrow of its own to
TensorFlow; `log` uses absl, not the C API, and `definition` the C++ of
TensorFlow for one thing the C API has not: the pass of tf2xla that makes a
loop of control flow v1 a `While` (`definition::Functionalize`). The dashed arrow is a debt:
`empiric node run` opens its session with the C API itself, which belongs in
`lib`.

There is no arrow between `definition` and `resources`: the daemon joins them,
by the names the definition declares.

- `definition` checks a graph with a `TF_Graph` only: no session.
- `resources` builds a small graph per action and runs it in a session on the
  server; it does not need the graph of the definition.
- If TensorFlow refuses the definition, it is read-only, and `resources/` works
  all the same.
- FUSE is of empiricd only: the modules know nothing of it.

## Now and target

| | Now | Target |
|---|---|---|
| definition | done: `lib/definition`, `cmd/empiricd/definition.cc` | |
| check | done: `definition::Checked`, a `TF_Graph`, no session | |
| resources | done: variables, tables and iterators in `lib/resources` and `resources/`; no `resources.cc` in empiricd, which keeps only the address of the server | queues, if needed |
| tensor as text | done, both ways: `lib/tensor` | |
| edits by commands | done: `empiric node mk`, `ch`, `rm`, checked on a snapshot by `definition::CheckPut` before the write | |
| temporary nodes | done: `nodes/tmp/`, always there (`tree`); its nodes live as long as the mount, never saved nor written for TensorBoard (`definition::Persistent`); no node out of it takes one (`edit.h`) | temporary functions |
| functions | done: `library/<f>/function.pbtxt` and `nodes/`, written as `nodes/` of the graph, and `mkdir`, `rmdir`, `mv` of a function; each change checks the function by a call of its own (`definition::CheckFunction`) | gradients |
| commands of functions | done: `empiric fn ls`, `show`, `mk`, `ch`, `mv`, `rm`, checked by `definition::CheckFunction` before a file is written; `fn mk --from` makes one of a scope, with a call in its place; `fn mk --from-loop` a `While` of a loop of control flow v1; `empiric node mk`, `ch`, `rm` of a body, with the attributes TensorFlow infers set by `attr` | |
| times of nodes | done: `_btime`, `_mtime`, `_ctime` in `definition/times`, of the graph and of each body, shown by `getattr`, set by `utimens` | |
| reference | done: `empiric op ls`, `show`, from the registry through `lib/attr` | descriptions of ops: the package of TensorFlow has few |
| run | done: `empiric node run`, the shebang in node files, the file `.empiric/server` at the root; a killed run stops its step on the server, and closes its session unless killed with `SIGKILL`; an error is cleaned and gets a `hint:` | |
| Debugger V2 | done: `node run --debug[=<mode>]`, debug ops in the graph of the run only, the main file set of the client, one run id per logdir, the flush of empiricd each second | `full-tensor`, once TensorBoard does not deadlock on it; loops of control flow |
| TensorBoard | done: `<graph>.events/` next to the graph, told in `.empiric/logdir`; the graph in `<logdir>/graph/` at the load and each save; `empiric board up`, `down`, `show` by target or source, `ls`; logs in `<graph>.logs/`, at `warning` by default, a process of its own, found in `/proc` | |
| mounts | done: one per graph, by a check of `mount up` and `flock` of empiricd; named by target or source; `mount up` is up once; `mount down` refuses a busy mount with its processes, `--lazy` stops it | |
| addresses | done: `--listen` of `lib/endpoint` for empiricd, `mount up`, `board up`; a port in use is an error with a free one in its `hint:` | |
| read of a file | done: one text per open, a snapshot in the handle; a resource gives one value per open | |

The steps, each checked with `tool/compare.sh`:

1. Rename: `graph/` → `schema/`, `model.cc` → `schema.cc`.
2. `runtime/` → the check in `schema/`, with no session.
3. `tensor/`, `data/` for variables, `resources/` in `layout` and `tree`.
4. Tables and iterators in `data/`.
5. `empiric node run`.
6. Rename: `schema` → `definition`, `data` → `resources`.

## Not done on purpose

- **A file system of its own for `resources/`.** One mount serves both: one
  daemon, one address.
- **One interface for both sources.** They share a name, not a behavior: one
  has `Commit()` and a file, the other neither.
- **A cache of the resources.** It would be a second owner.
- **Runs in empiricd.** The daemon is the mechanism; how to run and what to
  print is the client's.
- **TensorBoard in empiricd.** A board is a process of its own: it outlives
  a mount, shows many logdirs, and fails apart. empiricd only tells the
  logdir; the address of a board is of `empiric board show`, not of the
  mount.
- **`full-tensor` of `--debug`.** The plugin of TensorBoard deadlocks on
  its traces: its monitor of NaN reads the file of traces under a lock that
  its reader holds already. The values are what `node run` prints.
- **The debug ops in the definition.** They are of one run, as its feeds:
  the client adds them to its own copy of the graph.
- **Records of boards or mounts.** What runs comes from `/proc`: a pid file
  goes stale when a process dies.
- **A port picked in place of one in use.** `--listen` of a mount and of a
  board is one syntax, and a port in use is an error with a free one in its
  `hint:`: the address stays the one asked, and a restart gets the same.
- **A logdir by an option.** It is `<graph>.events/`: one place a graph
  names it by, after the unmount too; another disk is a symbolic link.
- **Two mounts of one graph.** Each empiricd saves its own copy: a copy of
  the graph is the way.
- **A mount or a board found from the current directory.** A command acts on
  the target or source it is told, as umount(8).
- **`start` and `stop`.** `up` and `down`, as `docker compose`: `up` brings
  to a state, and is up once; what is up already is left as it is. `down`
  of what is not up is an error, as of umount(8): a typo is not silent.
- **A board by its port.** A board is of a graph, and the graph names it.
- **A file of many values in `.empiric/`.** One value per file, so that a
  value is `cat`, not a format to parse.
