# src/cmd/empiricd/

## Purpose

Mounts a graph as a file system, where changing a file changes the graph, and
runs a TensorFlow server for it, in the foreground.

## Subfolders

```
main.cc         the command line, then the start and the loop of FUSE
container.h     the objects of the process
operations/     the FUSE operations, one header per operation
inner/graph/    the definition and its changes
inner/files/    the open files and what reads and commits them
inner/daemon/   what the process needs to start and serve
```

## Rules

- `empiricd` is one long process, so it is not put together as
  [empiric](../empiric/README.md) is: its objects are made once, by
  `Container`, in the order of their dependencies.
- `Container` only makes objects and hands them out. A class takes what it
  depends on in its constructor and knows nothing of the container; only
  `main()` and the operations see it, the operations as `private_data`
  (`Container::Current()`).
- `operations/` has one operation per header, named after its field in
  `fuse_operations` (`flush.h` also has `fsync`, and `mkdir.h` has `rmdir`).
- The packages of `inner/` follow the rules of
  [src/inner/](../../inner/README.md), and are used only by `empiricd`. The
  namespace follows the path: `empiric::cmd::empiricd::inner::graph`. Their
  free functions become classes a package at a time.
- The definition comes from
  [src/lib/definition/](../../lib/definition/README.md) and the server from
  [src/lib/tf/](../../lib/tf/README.md); this command connects them to FUSE.
- `FUSE_USE_VERSION` is defined only in `inner/files/fuse_api.h`; other files
  include it instead of `fuse.h`.
- The arguments and options are declared in `main()`, as
  [src/cmd/](../README.md) says: `empiricd [--listen <host:port>] [-v...]
  source target`, with no environment variables, and `empiricd --help` is
  generated from them. Their values are plain variables in `main()`, which
  passes them on: the classes of `inner/` know nothing about CLI11.
- FUSE gets no arguments from the user: `daemon::FuseServer` builds them from
  the options, such as `-d` for `-vvv`. A new FUSE option means a new option in
  `main()`.
- The mount's source is the graph file, by absolute path, and its type is
  `fuse.empiricd` (`-o fsname=<graph>,subtype=empiricd`): `mount` and `df`
  show `/tmp/vfs.pbtxt on /tmp/vfs type fuse.empiricd`, and
  [src/lib/mounts/](../../lib/mounts/README.md) uses this to find empiricd
  mounts for `empiric mount`.
- FUSE's own messages go to `daemon::FuseLogRouter` (`fuse_set_log_func`),
  under the `FUSE` log scope, following the `-v` levels: DEBUG, the requests
  that `-d` prints, appear with `-vvv`. It is set before `fuse_new()`.
- With `-vv` it reports what it does, as INFO, one line each: `loaded <graph>`,
  `mounted at <dir>, server grpc://127.0.0.1:<port>, logdir <dir>`, and every
  change, such as `write /nodes/z.pbtxt` or `rm /resources/w`.
- A graph is a TensorFlow `GraphDef`: text if its name ends in `.pbtxt`,
  binary otherwise. `definition::Load()` reads it and builds the indexes; an
  error is TensorFlow's message, which names the file.
- empiricd runs in the foreground, as a service in a container does, and never
  forks. `main()` runs straight through: command line, graph, server, mount,
  the FUSE loop, unmount. An unreadable graph, a port in use or a bad mount
  point exits with 1 before anything is mounted.
- SIGINT, SIGTERM, SIGHUP or `fusermount3 -u` end the loop; empiricd unmounts
  and exits with 0. A signal the parent ignores, such as SIGINT for `cmd &` in
  a shell without job control, stays ignored.
- `main()` blocks these signals first (`daemon::SignalGate`), so every thread
  it starts, including the server's threads, keeps them blocked; they are
  delivered to the main thread, where the loop waits, once the FUSE handlers
  are set. A signal that arrives while empiricd is starting, such as `empiric
  mount down` right after `up`, waits until then: empiricd mounts, unmounts at
  once and exits with 0, and never dies leaving a mount behind.
- A mount runs a TensorFlow server (`tf::StartServer()`). Clients reach it at
  the address in `.empiric/server`, `grpc://127.0.0.1:<port>` by default. A
  client can run any op, including reading and writing files, so the server
  listens on loopback only, unless `--listen` says otherwise (`0.0.0.0` for
  all interfaces; `[::1]:1561` for IPv6; `:1562` for another port; see
  [src/lib/endpoint/](../../lib/endpoint/README.md)). A port in use makes it
  exit with 1 before the server starts, reporting the process holding the port
  and a free port in a `hint:`. Nothing stops the server: it ends with the
  process.
- TensorFlow itself listens on all interfaces, whatever its `ServerDef` says:
  `GrpcServer::Init()` binds `0.0.0.0:<port>`. So empiricd defines its own
  `bind()` (`daemon::ListenBinder`), which the dynamic linker resolves for
  libtensorflow before libc's (`-Wl,--export-dynamic-symbol=bind` in the
  `Makefile`). For the server's port it replaces the all-interfaces address
  with the host from `--listen`, then calls libc's `bind()`. gRPC binds a
  single IPv6 socket for both families, `[::]:<port>`, so an IPv4 address is
  used in its mapped form, `::ffff:127.0.0.1`. `tests/listen-*.test.sh` check
  where it actually listens: if a new TensorFlow version binds differently,
  these tests fail instead of the server silently opening up.
- The `ServerDef` names the task by the same address, `127.0.0.1:<port>`: the
  server reaches itself through it, and an address it does not listen on
  would make every run fail.
- The `GraphDef` is the truth of the definition, one of the two sources of
  truth in [Architecture](../../../docs/architecture.md). It lives in
  `graph::Store`, with name indexes; `graph::Committer` keeps a copy checked by
  TensorFlow (a `definition::Checked`, a `TF_Graph` without a session: empiricd
  runs no graphs); `fuse_new()` passes the `Container` to the operations as
  `private_data`.
- A graph TensorFlow does not accept, for example one with an unknown op, is
  served read-only: empiricd says why at startup, and any change fails with
  `EROFS`.
- Every change goes through `graph::Committer`, from `NodeEditor`,
  `ScopeEditor` and `FunctionEditor`; most of them through its `Commit()`: a
  structural edit of a copy of the `GraphDef`
  ([definition/edit.h](../../lib/definition/edit.h)), the TensorFlow check in a
  checked graph, saving to the graph file (`source`), and then, under the lock,
  swapping in the new graph and then the new checked graph. A failure at any
  step changes nothing: a `ChangeError` with `ENOENT`, `EEXIST`, `EBUSY`,
  `EINVAL` (TensorFlow refused) or `EIO` (save failed).
- A new node is added to the existing checked graph (`Extend()`) without
  building a new one. Changing, removing or renaming a node builds a new
  checked graph, since a `TF_Graph` can only grow.
- The saved file is the `GraphDef` as empiricd keeps it: comments in a
  `.pbtxt` that are not node comments are lost, and a changed node has all its
  attributes.
- `nodes/tmp/` holds temporary nodes, for experiments: they run like any
  other node, live as long as the mount, and are never saved or written for
  TensorBoard (`definition::Persistent()`); a change to them alone writes no
  file, so the graph in git stays as it is. The mount's `graph.pbtxt` includes
  them, since a client reads the graph from there to run one. The scope always
  exists: it cannot be created (`EEXIST`), removed or moved (`EBUSY`). A
  temporary node may take any node as input, and no node outside `tmp/` may
  take a temporary one: `mv` out of `tmp/` makes a node persistent, and `mv`
  into it fails with `EBUSY` while a node outside uses the moved node. A graph
  file that contains a node in `tmp/` is not mounted: its nodes would be
  dropped at the next save.
- Changes are applied one at a time, under `graph::Committer::writer_`; readers
  do not wait for the TensorFlow check, only for the moment the change is
  swapped in.
- The tree comes from [src/lib/tree/](../../lib/tree/README.md), and the
  meaning of paths from [src/lib/layout/](../../lib/layout/README.md). It is
  not cached: `tree::Resolve()` builds the entry for a path from the graph on
  every request.
- An operation reads the graph through `graph::Store::Read()`, under a shared
  lock.
- `.empiric/` at the root describes the mount, one value per file, for the
  mount's clients: `server` holds `grpc://<host>:<port>`, for
  `empiric node run`; `logdir` holds the absolute path of the TensorBoard
  events directory. It is always `<graph>.events/` next to the graph (the
  graph's name with `.events` as the extension), with no option to change it:
  a graph has one logdir, which a copy of the graph does not share. To put it
  on another disk, make it a symbolic link. empiricd creates it.
- A graph is served by one empiricd only: a second one would save its own copy
  over the first one's edits. empiricd takes a `flock` on the logdir at
  startup and holds it until exit; the lock is on the logdir because a save
  replaces the graph file. If another process holds it, the error names that
  mount. A logdir that cannot be created, for example in a read-only
  directory, is only a warning: such a graph cannot be saved either.
- empiricd writes the graph there for TensorBoard, to the `graph` run
  (`<logdir>/graph/`, [src/lib/events/](../../lib/events/README.md)): on load
  and after each save, through `graph::Committer::Saved`, in save order. It is
  not the source of truth, the graph file is: an error writing it is a warning
  in the log, and the change stays in place.
- Runs of `empiric node run --debug` write Debugger V2 dumps to the root of the
  logdir, through debug ops on this server. TensorFlow buffers them, so
  empiricd flushes them to disk every second and on exit (`tfdbg::Flusher`,
  [src/lib/tfdbg/](../../lib/tfdbg/README.md)).
- Resources come from [src/lib/resources/](../../lib/resources/README.md):
  `resources/` lists the resources the definition declares, and empiricd keeps
  none of their values. Opening a resource reads its value from the server
  into the handle, once; the file has size 0, as in `/proc`, and is read with
  `direct_io`. A resource with no value on the server gives `ENODATA`.
- Only the graph is stored. What the file system can change:

  | Operation | Change to the graph | Refused with |
  |---|---|---|
  | write a `.pbtxt` in `nodes/`, new or existing | `Put()` of the node on close; the `.keep` of the scopes above it is removed | `EINVAL`: not a `NodeDef`, refused by TensorFlow, or a node outside `tmp/` takes a temporary one as input |
  | write `graph.pbtxt` | `PutGraph()` on close | `EINVAL` |
  | `rm` a node | `Remove()` | `EBUSY`: it is an input of another node |
  | `mv` a node | `Rename()`, and inputs follow; the `.keep` of the scopes above it is removed | `EEXIST`: the name is taken; `EBUSY`: moving into `tmp/` a node used by a node outside it |
  | `mkdir` | `MakeScope()`: a `NoOp` `<scope>/.keep` | `EEXIST`, also for `nodes/tmp` |
  | `rmdir` | `RemoveScope()`: removes its `.keep` | `ENOTEMPTY`: other nodes; `EBUSY`: `nodes/tmp` |
  | `mv` a directory | `RenameScope()`; the `.keep` of the scopes above it is removed | `EEXIST`; `EBUSY`: `nodes/tmp`, or moving into `tmp/` while a node outside uses one of the moved nodes |
  | any other file, or a directory named `*.pbtxt` | — | `EPERM` |
  | write, `rm`, `mv` a node, `mkdir`, `rmdir`, `mv` a scope in `library/<f>/nodes/` | as in `nodes/`, in the body of `f`; the `ret` of `f` follows a move | as in `nodes/`; `EBUSY`: used in `ret`; `EPERM`: a move out of the body; `EINVAL`: the change makes `f` fail its own check call (`CheckFunction()`) |
  | `mkdir library/<f>` | `MakeFunction()`: no arguments, outputs or body | `EEXIST`: a function or a TensorFlow op with that name exists |
  | write `library/<f>/function.pbtxt` | `PutFunction()`: everything except the body; the name comes from the path | `EINVAL`: has a `node_def`, a `ret` naming no node, or refused by TensorFlow |
  | `rmdir library/<f>` | `RemoveFunction()` | `EBUSY`: called by a node or a gradient; `ENOTEMPTY`: its body has nodes |
  | `mv library/<f> library/<g>` | `RenameFunction()`: the calls follow, both a node's `op` and a function in an attribute | `EEXIST`, as for `mkdir` |
  | `rm library/<f>/function.pbtxt`, `rmdir library/<f>/nodes` | — | `EPERM`: they are removed with the function, by `rmdir library/<f>` |
  | `rm` a resource | none: `resources::Destroy()`; the file stays while the resource is declared | `EPERM`: a `VariableV2` |
  | `cat` a resource | none: `resources::Read()` on open | `ENODATA`: no value; `EPERM`: an iterator |
  | anything else in `resources/` | — | `EPERM`, `EROFS` |

- A node reads as a block of `graph.pbtxt`, `node { ... }`, and can be written
  either that way or as the bare fields of a `NodeDef`
  (`printf 'op: "NoOp"' > z.pbtxt`). Text with more than one node is refused
  with `EINVAL`.
- The path is the node's name: `name:` in the written text is ignored, so
  `cp x.pbtxt y.pbtxt` creates the node `y`.
- The `#` lines at the top of a node file, and right above `node {` in
  `graph.pbtxt`, are the node's comment: its `_comment` attribute, see
  [src/lib/definition/](../../lib/definition/README.md). Text without them
  drops the comment. A `.pbtxt` graph file is read and saved like
  `graph.pbtxt`; a `.pb` keeps the comment as the attribute.
- `stat` times come from the tree, see
  [src/lib/tree/](../../lib/tree/README.md): each node has its own, stored in
  the graph file as its `_btime`, `_mtime` and `_ctime` attributes, which no
  file in the mount shows. Every change sets them, through
  `definition::Stamp()` in `graph::Committer::Finish()`, so `ls -lt`, `find
  -newer` and `make` see what changed; a node rewritten with the same text
  keeps them. The access time equals the mtime: no access time is kept.
- `utimens` (`touch`, `cp -p`) sets the `_mtime` of a node, of `nodes/` or of a
  body, and sets its `_ctime` to now, through `graph::NodeEditor::Touch()`,
  which TensorFlow does not re-check; elsewhere it succeeds and changes
  nothing. A birth time is kept, but FUSE's `stat` has no field for it.
- Refused text is logged with its first error, such as
  `write /nodes/e.pbtxt: 1:5: Message type "tensorflow.NodeDef" has no field
  named "not".`
- A written node gets the attributes TensorFlow infers (`T`, `N`) and the
  defaults, and reads back with them. `graph.pbtxt` is a whole `GraphDef` and
  is imported as is: its nodes need all their attributes.
- A file open for writing keeps its text in its handle until `close()`: a
  refused change is reported as the error from `close()`, and the empiricd log
  has TensorFlow's message. A shell does not report errors from `close()`, so
  `printf ... > y.pbtxt` says nothing when the change is refused; `cp` and
  editors do report them.
- `flush` commits only a file that was written to: a shell opens `> file` and
  closes a copy of the descriptor before writing. A file only truncated with
  `O_TRUNC` is committed on its last close (`release`).
- A file being created by `create` exists for the process that opened it until
  it is closed; if the node is refused, the file disappears.
- A file open for reading keeps the text it had at `open()` in its handle: a
  change to the graph while it is being read does not show up in it, just as a
  file replaced by `rename()` keeps its old text for those who opened it. The
  next open sees the change. The file is read with `direct_io`, up to the end
  of that text rather than up to the size from `getattr`, which reflects the
  graph as it is now.
- The kernel caches no data, attributes or names (`operations/init.h`): a node
  may read back differently from how it was written, and the graph changes
  under the files.
- Tools that write a temporary file and rename it over the original
  (`sed -i`, JetBrains "safe write") do not work: the temporary file is
  refused. Neovim works with its defaults; Vim needs
  `set backupcopy=yes noswapfile`.
- Gradients in the `library` are not read.
