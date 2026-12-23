# Architecture

How empiric is built, and why. This document describes the target design the
code is moving toward; the table [Now and target](#now-and-target) shows what
is already done.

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
    logdir[("graph.events/ next to it:<br/>the logdir, TensorBoard events,<br/>Debugger V2 dumps")]

    person -->|files| fs
    edits -->|"check on a snapshot,<br/>then files"| fs
    fs -->|"nodes/, library/, graph.pbtxt"| definition
    fs -->|"resources/"| resources
    definition <-->|load, save| file
    definition -.->|"declares resources by name<br/>(one way)"| resources
    resources -->|small graph per action| rm
    runs -->|"own session,<br/>snapshot of graph.pbtxt"| rm
    runs -->|"read graph.pbtxt,<br/>.empiric/server"| fs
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
| a change | one `Commit()` | a step of a run; `rm resources/x` |

The TensorBoard events in the logdir are neither: they are a view, written by
both and owned by neither. empiricd writes the graph there, just as it writes
`graph.pbtxt`; the summary ops of a run write the rest on the server. The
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

1. **Definition.** Only `Commit()` changes the `GraphDef`: a structural edit of
   a copy, the TensorFlow check, setting the node times, saving, and then
   swapping in the copy under the lock. A refused edit changes nothing. A
   client may check an edit first, on its own snapshot, to explain a refusal;
   the check in `Commit()` is still the one that counts.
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
5. **A run is a process.** `empiric node run` reads `graph.pbtxt` once, opens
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
handle. On close, `Commit()` puts the node into a copy of the `GraphDef`,
TensorFlow checks it, the graph file is saved, and the new graph replaces the
old one.

**An edit by a command.** A write can only return an errno, such as `Invalid
argument`; empiricd logs the reason. So `empiric node mk`, `ch`, `rm` and
`empiric fn mk`, `ch`, `mv`, `rm` read `graph.pbtxt` once, apply the edit to
that snapshot with the same check as `Commit()` (`definition::CheckPut`,
`definition::CheckFunction`), and explain why TensorFlow refuses it, with a
`hint:`. Only an edit that passes is written, as a file, and it goes through
`Commit()` like any other. If the graph changes in the meantime, `Commit()`
may still refuse it; the command then points to the log.

**A function.** `library/<f>/` is a function in the graph's library:
`function.pbtxt` holds its `FunctionDef` without the body, and `nodes/` holds
the body, one file per node, as in the graph's `nodes/`. A body is written the
same way as the graph: with files, `mkdir`, `rmdir` and `mv`, or with the
commands. In a body, an input is `x` for an argument, `mul:z:0` for an output,
and `^mul` for a control input. TensorFlow checks a body only when it is
called, so every change checks the function with a call of its own, on
placeholders (`definition::CheckFunction`). Attributes that TensorFlow infers
in a graph, such as `T`, are set in a body by `attr`. `empiric fn mk --from`
turns a scope into a function and puts a call in its place, in a single write
of `graph.pbtxt`. `empiric fn mk --from-loop` turns a control flow v1 loop, as
built by `tf.while_loop`, into a `While` with one function for the body and
one for the condition. It uses TensorFlow's XLA pass for this
(`definition::Functionalize`), and the client then renames the result to our
names.

**Node times.** A node keeps its times as the attributes `_btime`, `_mtime`
and `_ctime`. They are part of the definition and saved in the graph file, so
they survive a restart. `Commit()` sets them by comparing each node, without
its times, to its previous version; nodes of a body are matched by function
name and node name. `touch` sets `_mtime`. The files in the mount report these
times through `stat`; the text of a node and `graph.pbtxt` leave them out. A
function and its files have the time of the last change to the graph.

**The graph for TensorBoard.** On load and after each save, empiricd writes
the graph as an event to `<logdir>/graph/`, the `graph` run in TensorBoard
(`lib/events`). Like `graph.pbtxt`, it is a view of the definition: the graph
file remains the truth, and a failure to write the event is only a warning.
The other events, scalars and histograms, come from runs: the graph's summary
ops write them on the server.

**One graph, one mount.** Each mount is an empiricd process with its own copy
of the graph, so two mounts of the same graph would each save their own copy
and lose each other's edits. This differs from a disk mounted twice, which the
kernel serves with a single superblock. So a graph can be mounted only once:
`mount up` refuses a second mount, and empiricd holds a `flock` on the graph's
logdir until it exits. A copy of the graph is a separate graph, with its own
logdir.

**Names.** A mount is identified by its target or its source, as in
umount(8): one graph has at most one mount, so the source is unambiguous. A
board is identified the same way and shows the graph's logdir. No command
looks at the current directory, just as the system commands do not.

**Up and down.** `up` brings a mount or a board to a desired state, like
`docker compose up`, so it is idempotent: the same graph at the same target,
or a board on the same logdir, is left as it is and reported as if just
started, with exit code 0. A script can safely run it again. `down` on
something that is not up is an error, as in umount(8), so a typo does not
pass silently.

**Unmounting.** As with umount(8), a busy mount (a process has its current
directory or an open file in it) is not stopped, and the error lists the
processes. `--lazy` stops it anyway: the mount leaves the tree, and those
processes are left with a directory that belongs to no mount.

**A board.** `empiric board up /mnt/g` starts `tensorboard` on the logdir of
the mounted graph as a separate process: it outlives the mount, and empiricd
knows nothing about it. The link goes one way, graph → board, by path. Which
boards exist is read from `/proc`, as for mounts: there is no pid file to go
stale.

**The files of a mount.** Information about the mount itself, apart from its
graph, is in the hidden `.empiric/` directory, one value per file, readable
with `cat`: `server`, the address of its server, and `logdir`. A client finds
the root of a mount the way git finds `.git/`: the nearest parent directory
that contains `.empiric/`. A copy of `graph.pbtxt` and `nodes/` is not a
mount.

**Addresses.** A mount and a board each listen on one address, set with
`--listen` in one syntax (`lib/endpoint`): `<host>:<port>`, `<host>` or
`:<port>`, with the missing part taken from the default: `127.0.0.1:1561` for
a mount's server and `127.0.0.1:6006` for a board. The default is loopback
because a client of the server can run any op, file operations included;
listening on all interfaces (`--listen 0.0.0.0`) happens only on request, for
example to reach it from outside a container. A port in use is an error
before anything starts, reporting the process that holds it and suggesting a
free port in its `hint:`. The address is never changed silently, so a restart
gets the same one. A client does not remember the address: it reads it from
`.empiric/server`.

**A run.** `./y.pbtxt --input x=3`: the kernel starts
`empiric node run ./y.pbtxt --input x=3` through the shebang. The client finds
the root of the mount, reads `graph.pbtxt` once and the address from
`.empiric/server`, and runs `y` on the server. Changes to the graph made in the
meantime do not affect it: it has its own copy. A TensorFlow error is reduced
to its message (`tf::Clean`) and followed by a `hint:` derived from the
snapshot: the `--input` for each placeholder the run needs, with its type and
shape, or the node that initializes a variable that has no value yet.

**A run with --debug.** This is for TensorBoard's Debugger V2. After the
import, the client adds debug ops to its own copy of the graph: a summary of
each output of the nodes it runs (`lib/probe`), then an op that writes it,
named `empiric_debug/...`, as targets of the run (`lib/tfdbg`). They run on
the server and write to the root of the logdir, the only place the plugin
reads. The graph of the run belongs to the client, so the client writes it
there too, in a file set of its own, which is the main one, because the reader
takes graphs only from the first file set. A single run ID per logdir ties
together the file sets of all clients and servers of the graph. TensorFlow's
writer buffers the traces, so empiricd flushes it every second.
`graph.pbtxt` does not change.

**The reference.** `empiric op` reads the op registry of the TensorFlow build
that empiric links against: no mount and no server needed. It is the same
registry that checks the definition, so what it reports is exactly what
`Commit()` accepts.

**A resource.** `cat resources/w`: empiricd finds `w` among the resources
declared by the definition, builds a small graph for it (`VarHandleOp` →
`ReadVariableOp`) and runs it on the server. `rm resources/w` runs
`DestroyResourceOp`. The text form of a tensor comes from `tensor/`, the same
one `empiric node run` prints.

## Modules

```mermaid
flowchart TB
    subgraph external["external"]
        tensorflow["TensorFlow<br/>C API, tf2xla C++,<br/>protobuf, absl"]
        fuse["libfuse3"]
        cli["CLI11"]
    end

    subgraph inner["inner"]
        op_registry["inner::op::Registry<br/>the ops of TensorFlow,<br/>their kernels"]
        text_colorizer["inner::text::Colorizer<br/>roles, their colors"]
        process_launcher["inner::process::Launcher<br/>a program in the background,<br/>waited for"]
    end

    subgraph lib["lib"]
        tf["tf<br/>status, server"]
        tensor["tensor<br/>tensor ↔ text, .npy, .pb"]
        attr["attr<br/>attributes from text,<br/>inference in bodies"]
        events["events<br/>the graph for TensorBoard"]
        probe["probe<br/>a summary of a tensor<br/>on the server"]
        tfdbg["tfdbg<br/>Debugger V2: debug ops,<br/>graphs, flush"]
        definition["definition<br/>GraphDef, edits, functions, loops,<br/>load, save, check, times,<br/>declared resources"]
        resources["resources<br/>read, destroy a resource"]
        layout["layout<br/>path ↔ name"]
        tree["tree<br/>the tree of a mount"]
        walk["walk<br/>inputs, consumers, feeds<br/>of a node"]
        client["client<br/>the root of a mount,<br/>.empiric/ server, logdir"]
        mounts["mounts<br/>empiricd mounts:<br/>by target or source, logdir, busy"]
        boards["boards<br/>TensorBoard boards:<br/>by target or source, listen"]
        endpoint["endpoint<br/>--listen, a port in use,<br/>a server that answers"]
        spawn["spawn<br/>a program in the background,<br/>its log"]
        log["log<br/>messages, -v"]
        style_["style<br/>--color: when a stream<br/>takes colors"]
        version["version<br/>--version"]
        cli11["cli11<br/>--help"]
    end

    subgraph cmd["cmd"]
        empiricd["empiricd<br/>FUSE, definition store,<br/>resource access"]
        empiric["empiric<br/>common: show, mk, ch, rm<br/>node: run, show, mk, ch, rm<br/>fn: ls, show, mk, ch, mv, rm<br/>mount: up, down, show, ls<br/>board: up, down, show, ls, inspect<br/>op: ls, show<br/>tensor: diff"]
    end

    tf --> tensorflow
    tensor --> tf
    definition --> tf
    definition --> tensorflow
    definition --> layout
    op_registry --> tf
    process_launcher --> spawn
    style_ --> text_colorizer
    attr --> op_registry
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
    log --> style_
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
    empiric --> op_registry
    empiric --> text_colorizer
    empiric --> process_launcher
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
    empiric --> log & style_ & version & cli11
    empiric -.->|"session: to move to lib"| tensorflow
```

An arrow means "uses". The groups are the directories: `cmd` is `src/cmd/`,
the programs; `inner` is `src/inner/`, the shared classes; `lib` is
`src/lib/`, the older shared modules, which move to `inner` a class at a
time; `external` is third-party code. A module that calls the C API through
`tf` has no arrow of its own to TensorFlow. `log` uses absl, not the C API, and
`definition` uses TensorFlow's C++ API for the one thing the C API lacks: the
tf2xla pass that turns a control flow v1 loop into a `While`
(`definition::Functionalize`). The dashed
arrow is technical debt: `empiric node run` opens its session with the C API
directly (`node::RunSession`), and that code belongs in `src/inner/`.

There is no arrow between `definition` and `resources`: the daemon connects
them, through the names the definition declares.

- `definition` checks a graph with a `TF_Graph` only: no session.
- `resources` builds a small graph per action and runs it in a session on the
  server; it does not need the definition's graph.
- If TensorFlow rejects the definition, the definition becomes read-only, and
  `resources/` still works.
- Only empiricd knows about FUSE: the modules know nothing about it.

## Now and target

| | Now | Target |
|---|---|---|
| shared code | `src/lib/`, modules of functions; `inner::op::Registry`, `inner::text::Colorizer`, `inner::process::Launcher` and more in `src/inner/` | classes that are given what they depend on, by the [rules of classes](../src/inner/README.md); no `src/lib/` |
| definition | done: `lib/definition`, `cmd/empiricd/inner/graph/definition.cc` | |
| check | done: `definition::Checked`, a `TF_Graph`, no session | |
| resources | done: variables, tables and iterators in `lib/resources` and `resources/`; no `resources.cc` in empiricd, which keeps only the server address | queues, if needed |
| tensor as text | done, in both directions: `lib/tensor` | |
| edits by commands | done: `empiric node mk`, `ch`, `rm`, checked on a snapshot by `definition::CheckPut` before writing | |
| temporary nodes | done: `nodes/tmp/`, always present (`tree`); its nodes live as long as the mount and are never saved or written for TensorBoard (`definition::Persistent`); no node outside it may use one as input (`edit.h`) | temporary functions |
| functions | done: `library/<f>/function.pbtxt` and `nodes/`, written like the graph's `nodes/`, plus `mkdir`, `rmdir` and `mv` of a function; each change checks the function with a call of its own (`definition::CheckFunction`) | gradients |
| function commands | done: `empiric fn ls`, `show`, `mk`, `ch`, `mv`, `rm`, checked by `definition::CheckFunction` before a file is written; `fn mk --from` turns a scope into a function, with a call in its place; `fn mk --from-loop` turns a control flow v1 loop into a `While`; `empiric node mk`, `ch`, `rm` inside a body, with the attributes TensorFlow infers set by `attr` | |
| node times | done: `_btime`, `_mtime`, `_ctime` in `definition/times`, for the graph and each body, reported by `getattr`, set by `utimens` | |
| reference | done: `empiric op ls`, `show`, from the registry through `OpRegistry` | op descriptions: the TensorFlow package includes few |
| run | done: `empiric node run`, the shebang in node files, the `.empiric/server` file at the root; a killed run stops its step on the server and closes its session, unless killed with `SIGKILL`; errors are cleaned up and get a `hint:` | |
| Debugger V2 | done: `node run --debug[=<mode>]`, debug ops only in the run's own graph, the client's main file set, one run ID per logdir, empiricd flushing every second | `full-tensor`, once TensorBoard no longer deadlocks on it; control flow loops |
| TensorBoard | done: `<graph>.events/` next to the graph, exposed in `.empiric/logdir`; the graph in `<logdir>/graph/` on load and on each save; `empiric board up`, `down`, `show` by target or source, `ls`; logs in `<graph>.logs/`, at `warning` level by default; a separate process, found through `/proc` | |
| mounts | done: one per graph, enforced by a check in `mount up` and a `flock` held by empiricd; identified by target or source; `mount up` is idempotent; `mount down` refuses a busy mount and lists its processes, `--lazy` stops it anyway | |
| addresses | done: `--listen` from `lib/endpoint` for empiricd, `mount up`, `board up`; a port in use is an error that suggests a free port in its `hint:` | |
| file reads | done: one text per open, a snapshot kept in the handle; a resource gives one value per open | |
| images | the `dev` stage of the `Dockerfile`: the environment to build and work in, a shell by default, run with `--init` | a published `runtime` stage: the commands by `make install`, TensorFlow and TensorBoard, no compilers; `tini` as `ENTRYPOINT`, since TensorBoard ignores SIGTERM as PID 1; the command given in `docker run` (`empiricd ...` or `empiric board up --foreground ...`), as the image has two programs; `board up --foreground` so that a board can be the main process of a container; a `compose.yaml` with empiricd and a board in two containers, sharing the directory of the graph |

## Not done on purpose

- **A separate file system for `resources/`.** One mount serves both: one
  daemon, one address.
- **One interface for both sources.** They share a name, not a behavior: one
  has `Commit()` and a file, the other has neither.
- **A resource cache.** It would be a second owner.
- **Runs inside empiricd.** The daemon is the mechanism; how to run and what
  to print is up to the client.
- **TensorBoard inside empiricd.** A board is a separate process: it outlives
  a mount, can show many logdirs, and fails independently. empiricd only
  reports the logdir; a board's address comes from `empiric board show`, not
  from the mount.
- **`full-tensor` mode for `--debug`.** The TensorBoard plugin deadlocks on
  its traces: its NaN monitor reads the trace file under a lock its reader
  already holds. To see values, use what `node run` prints.
- **Debug ops in the definition.** They belong to a single run, like its
  feeds: the client adds them to its own copy of the graph.
- **Records of boards or mounts.** What is running is read from `/proc`: a pid
  file goes stale when a process dies.
- **Picking another port when one is in use.** `--listen` for a mount and for
  a board share one syntax, and a port in use is an error that suggests a free
  port in its `hint:`: the address stays the one requested, and a restart gets
  the same one.
- **A logdir set by an option.** It is always `<graph>.events/`: the graph
  identifies it, even after unmounting. To use another disk, make it a
  symbolic link.
- **Two mounts of one graph.** Each empiricd saves its own copy; make a copy
  of the graph instead.
- **Finding a mount or a board from the current directory.** A command acts on
  the target or source it is given, as umount(8) does.
- **`start` and `stop`.** It is `up` and `down`, as in `docker compose`: `up`
  brings things to a state and is idempotent, so what is already up is left as
  it is. `down` on something that is not up is an error, as in umount(8), so a
  typo does not pass silently.
- **Identifying a board by its port.** A board belongs to a graph, and the
  graph identifies it.
- **A file with many values in `.empiric/`.** One value per file, so reading a
  value is just `cat`, with no format to parse.
