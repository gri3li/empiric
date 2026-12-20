# src/cmd/empiricd/

## Purpose

Mounts a graph as a file system, where a change of a file is a change of the
graph, and runs a server of TensorFlow for it, in the foreground.

## Subfolders

- `operations/` — the operations of FUSE, a header per operation.

## Rules

- The files: `main.cc` reads the command line and starts the server and
  FUSE, `definition.cc` holds the definition and changes it, `mount.cc` holds the
  files open for writing, `operations/` has an operation of FUSE per header,
  named as the field of `fuse_operations` (`flush.h` has `fsync` too,
  `mkdir.h` has `rmdir`).
- The definition is of [src/lib/definition/](../../lib/definition/README.md), the server of
  [src/lib/tf/](../../lib/tf/README.md); this command puts them together with
  FUSE.
- `FUSE_USE_VERSION` is set in `fuse_api.h` only; other files include
  it instead of `fuse.h`.
- The arguments and options are in `main()`, as [src/cmd/](../README.md)
  says: `empiricd [--listen <host:port>] [-v...] source target`, with no variables of
  the environment, and `empiricd --help` is made from them. Their values are
  plain variables of `main()`, which passes them on: `Serve()` knows nothing
  of CLI11.
- FUSE gets no arguments of the user: `Serve()` makes them from the options,
  such as `-d` for `-vvv`. A new option of FUSE is a new option in `main()`.
- The source of the mount is the graph file, its absolute path, and its type
  `fuse.empiricd` (`-o fsname=<graph>,subtype=empiricd`): `mount` and `df`
  show `/tmp/vfs.pbtxt on /tmp/vfs type fuse.empiricd`, and
  [src/lib/mounts/](../../lib/mounts/README.md) finds the mounts of empiricd
  by it, for `empiric mount`.
- What FUSE says comes to `LogOfFuse()` (`fuse_set_log_func`), as the scope
  `FUSE` of the log, by the levels of `-v`: DEBUG, the requests of `-d`,
  with `-vvv`. Set before `fuse_new()`.
- With `-vv` it says what it does, as INFO, a line each: `loaded <graph>`, `mounted at
  <dir>, server grpc://127.0.0.1:<port>, logdir <dir>`, and each change, as `write
  /nodes/z.pbtxt` or `rm /resources/w`.
- A graph is a `GraphDef` of TensorFlow: text if its name ends in `.pbtxt`,
  binary otherwise. `definition::Load()` reads it and makes the indexes; an error is
  the message of TensorFlow, which names the file.
- empiricd runs in the foreground, as a service in a container does, and never
  forks. `main()` goes straight through: command line, graph, server, mount, the
  loop of FUSE, unmount. A graph that cannot be read, a taken port or a bad
  mount point exits 1 before anything is mounted.
- SIGINT, SIGTERM, SIGHUP or `fusermount3 -u` end the loop; empiricd unmounts
  and exits 0. A signal that the parent ignores, such as SIGINT of `cmd &` in
  a shell without job control, stays ignored.
- `main()` blocks these signals first, so every thread it starts, those of
  the server among them, keeps them blocked; they come to the main thread
  once the handlers of FUSE are set, where the loop waits. One that comes
  while empiricd starts, as `empiric mount down` right after `up`, waits for
  them: empiricd mounts, unmounts at once and exits 0, and never dies with a
  mount left behind.
- A mount runs a server of TensorFlow (`tf::StartServer()`). Clients reach it
  at the address in the file `.empiric/server`, `grpc://127.0.0.1:<port>` by default. A
  client can run any operation, reading and writing files included, so the
  server listens at the loopback only, unless `--listen` says otherwise
  (`0.0.0.0` for all the interfaces; `[::1]:1561` for IPv6; `:1562` for
  another port; [src/lib/endpoint/](../../lib/endpoint/README.md)). A port
  in use exits 1 before the server starts, with the process that holds it
  and a free port in a `hint:`. Nothing stops it: it ends with the
  process.
- TensorFlow itself listens at all the interfaces, whatever its `ServerDef`
  says: `GrpcServer::Init()` binds `0.0.0.0:<port>`. So empiricd defines
  `bind()` (`listen.cc`), which the dynamic linker gives libtensorflow before
  the one of libc (`-Wl,--export-dynamic-symbol=bind` in the `Makefile`): for
  the port of the server it puts the host of `--listen` in place of all the
  interfaces, then calls the `bind()` of libc. gRPC binds one socket of IPv6
  for both families, `[::]:<port>`; an address of IPv4 goes there mapped,
  `::ffff:127.0.0.1`. `test/listen-*.test.sh` check where it listens: if a new
  TensorFlow binds another way, they fail rather than the server open up.
- The `ServerDef` names the task by the same address, `127.0.0.1:<port>`: the
  server reaches itself by it, and an address it does not listen at would
  fail every run.
- The `GraphDef` is the truth of the definition, one of the two sources of truth
  of [ARCHITECTURE.md](../../../ARCHITECTURE.md). It is in the `Definition` with
  indexes of names and a copy of it that TensorFlow checked (a
  `definition::Checked`, a `TF_Graph` with no session: empiricd runs no graph);
  `fuse_new()` passes the definition to the operations as `private_data`.
- A graph that TensorFlow does not accept, such as with an operation it does
  not know, is shown read-only: empiricd says why at the start, and a change
  gives `EROFS`.
- Every change goes through one `Commit()`: the structural change of a copy of
  the `GraphDef` ([definition/edit.h](../../lib/definition/edit.h)), the check of
  TensorFlow in a checked graph, the save to the graph file, `source`, and then,
  under the lock, the new graph in place, and the checked graph after it. A refusal at any of them
  changes nothing: `ChangeError` with `ENOENT`, `EEXIST`, `EBUSY`, `EINVAL`
  (TensorFlow refused) or `EIO` (no save).
- A new node goes into the checked graph (`Extend()`): no new one is made. A
  change of a node, a removal or a renaming makes a new checked graph, since
  a `TF_Graph` only grows.
- The saved file is the `GraphDef` as empiricd keeps it: the comments of a
  `.pbtxt` go, and a changed node has all its attributes.
- `nodes/tmp/` holds the temporary nodes, for a try: they run as any, live as
  long as the mount, and are never saved, nor written for TensorBoard
  (`definition::Persistent()`); a change of them alone writes no file, so
  the graph in git stays as it is. `graph.pbtxt` of the mount has them, as
  a client reads the graph there to run one. The scope is always there: it
  cannot be made (`EEXIST`), removed or moved (`EBUSY`). A temporary node
  takes any node, and no node out of `tmp/` takes one: `mv` out of `tmp/`
  makes a node persistent, and `mv` into it is `EBUSY` while a node out of
  it takes the node. A graph file with a node of `tmp/` is not mounted: its
  nodes would be dropped at the next save.
- Changes come one by one, under `Definition::writer_`; readers do not wait for the
  check of TensorFlow, only for the moment the change is put in place.
- The tree is of [src/lib/tree/](../../lib/tree/README.md), and what a path
  means of [src/lib/layout/](../../lib/layout/README.md). It is not kept:
  `tree::Resolve()` makes the entry of a path from the graph at each request.
- An operation reads the graph through `Definition::Read()`, under a shared lock.
- `.empiric/` at the root has what the mount is, one value per file, for
  the clients of the mount: `server` has `grpc://<host>:<port>`, for
  `empiric node run`; `logdir` has the directory of the events of
  TensorBoard, absolute: `<graph>.events/` next to the graph, its name with
  `.events` for the extension, always, with no option: a graph has one
  logdir, which a copy of it does not share. On another disk, it is a
  symbolic link. empiricd creates it.
- A graph is served by one empiricd: a second would save its own copy over
  the edits of the first. empiricd takes `flock` on its logdir at the start,
  held to the end; on the logdir, as a save replaces the graph file. Held by
  another, it is an error that names the mount. A logdir that cannot be
  made, in a directory only for reading, is a warning: such a graph is not
  saved either.
- empiricd writes the graph there for TensorBoard, to the run `graph`
  (`<logdir>/graph/`, [src/lib/events/](../../lib/events/README.md)): at the
  load and after each save, by `Definition::Saved`, in the order of the
  saves. It is not the truth, the graph file is: an error of it is a
  warning in the log, and the change stays made.
- The runs of `empiric node run --debug` write the dumps of Debugger V2 to
  the root of the logdir, by debug ops on this server. TensorFlow keeps them
  in a buffer, so empiricd writes them to the disk each second and at its
  end (`tfdbg::Flusher`, [src/lib/tfdbg/](../../lib/tfdbg/README.md)).
- The resources are of [src/lib/resources/](../../lib/resources/README.md): `resources/` has
  the resources that the definition declares, and empiricd keeps none of their
  values. `open` of a resource reads its value from the server into the
  handle, once; the file has the size 0, as in `/proc`, and is read with
  `direct_io`. A resource with no value on the server gives `ENODATA`.
- Only the graph is kept. What the file system can change:

  | Operation | Change of the graph | Refused with |
  |---|---|---|
  | write a `.pbtxt` in `nodes/`, new or not | `Put()` of the node at its close; the `.keep` of the scopes above it goes | `EINVAL`: not a `NodeDef`, TensorFlow refused it, or a node out of `tmp/` takes a temporary one |
  | write `graph.pbtxt` | `PutGraph()` at its close | `EINVAL` |
  | `rm` of a node | `Remove()` | `EBUSY`: an input of another node |
  | `mv` of a node | `Rename()`, and the inputs follow; the `.keep` of the scopes above it goes | `EEXIST`: the name is taken; `EBUSY`: into `tmp/`, a node out of it takes it |
  | `mkdir` | `MakeScope()`: a `NoOp` `<scope>/.keep` | `EEXIST`, `nodes/tmp` too |
  | `rmdir` | `RemoveScope()`: its `.keep` | `ENOTEMPTY`: other nodes; `EBUSY`: `nodes/tmp` |
  | `mv` of a directory | `RenameScope()`; the `.keep` of the scopes above it goes | `EEXIST`; `EBUSY`: `nodes/tmp`, or into `tmp/` while a node out of it takes one moved |
  | any other file, a directory named `*.pbtxt` | — | `EPERM` |
  | write, `rm`, `mv` of a node, `mkdir`, `rmdir`, `mv` of a scope in `library/<f>/nodes/` | as in `nodes/`, in the body of `f`; the `ret` of `f` follows a move | as in `nodes/`; `EBUSY`: in the `ret`; `EPERM`: a move out of the body; `EINVAL`: `f` with it refused by its own call (`CheckFunction()`) |
  | `mkdir library/<f>` | `MakeFunction()`: no arguments, outputs or body | `EEXIST`: a function or an op of TensorFlow of that name |
  | write `library/<f>/function.pbtxt` | `PutFunction()`: all of it but the body, the name of the path | `EINVAL`: a `node_def`, a `ret` of no node, TensorFlow refused it |
  | `rmdir library/<f>` | `RemoveFunction()` | `EBUSY`: a node or a gradient calls it; `ENOTEMPTY`: its body has nodes |
  | `mv library/<f> library/<g>` | `RenameFunction()`: the calls follow, the `op` of a node and a function in an attribute | `EEXIST`, as `mkdir` |
  | `rm library/<f>/function.pbtxt`, `rmdir library/<f>/nodes` | — | `EPERM`: they go with the function, by `rmdir library/<f>` |
  | `rm` of a resource | none: `resources::Destroy()` of it; the file stays while declared | `EPERM`: a `VariableV2` |
  | `cat` of a resource | none: `resources::Read()` at open | `ENODATA`: no value; `EPERM`: an iterator |
  | anything else in `resources/` | — | `EPERM`, `EROFS` |

- A node reads as a block of `graph.pbtxt`, `node { ... }`, and is written as
  that or as the fields of a `NodeDef` alone (`printf 'op: "NoOp"' > z.pbtxt`).
  A text with more than one node is refused with `EINVAL`.
- The path is the name of a node: `name:` in a written text is not read, so
  `cp x.pbtxt y.pbtxt` makes the node `y`.
- The lines of `#` at the top of a node, and right above `node {` in
  `graph.pbtxt`, are the comment of the node: its attribute `_comment`, of
  [src/lib/definition/](../../lib/definition/README.md). A text with none drops it.
  The graph file, if `.pbtxt`, is read and saved as `graph.pbtxt`; a `.pb`
  keeps the comment as the attribute.
- The times of `stat` are those of the tree, of
  [src/lib/tree/](../../lib/tree/README.md): a node has its own, kept in the
  file of the graph as its attributes `_btime`, `_mtime`, `_ctime`, which
  no file of the mount shows. Each change sets them, by
  `definition::Stamp()` in `Definition::Finish()`, so `ls -lt`, `find
  -newer` and `make` see what changed; a node written with the same text keeps
  them. The access time is the mtime: none is kept.
- `utimens` (`touch`, `cp -p`) sets the `_mtime` of a node, of `nodes/` or
  of a body, and
  its `_ctime` to now, by `Definition::Touch()`, which TensorFlow does not
  check again; elsewhere it says yes and changes nothing. A birth time is
  kept, but `stat` of FUSE has no place for it.
- A refused text is logged with its first error, as
  `write /nodes/e.pbtxt: 1:5: Message type "tensorflow.NodeDef" has no field
  named "not".`
- A written node gets the attributes TensorFlow infers (`T`, `N`) and the
  defaults; it reads back with them. `graph.pbtxt` is a whole `GraphDef` and
  is imported as it is: its nodes need all their attributes.
- A file open for writing keeps its text in its handle until close(): the
  error of a refused change is the one close() gives, and the log of empiricd
  has the message of TensorFlow. A shell does not tell of an error of close(),
  so `printf ... > y.pbtxt` says nothing when refused; `cp` and editors do.
- `flush` commits only a file written to: a shell opens `> file` and closes a
  copy of the descriptor before it writes. A file only emptied by `O_TRUNC` is
  committed at its last close (`release`).
- A file being made by `create` is there for its opener until it is closed;
  if the node is refused, it is gone.
- A file open for reading keeps the text it had at open(), in its handle: a
  change of the graph while it is read is not in it, as a file replaced by
  `rename()` keeps its text for those who opened it. The next open has the
  change. The file is read with `direct_io`, to the end of that text and not
  to the size of `getattr`, which is of the graph as it is now.
- The kernel caches no data, attributes or names (`init.h`): a node reads back
  other than written, and the graph changes under the files.
- Tools that write a temporary file and rename it over the file (`sed -i`, the
  safe write of JetBrains) do not work: the temporary file is refused. Neovim
  works with its defaults; Vim needs `set backupcopy=yes noswapfile`.
- The gradients of the `library` are not read.
