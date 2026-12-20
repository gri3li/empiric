# src/cmd/empiric/

## Purpose

The client of an [empiricd](../empiricd/README.md) mount: what files alone do
not provide.

## Subfolders

- `commands/` — the commands, one header per command: endpoints only.

## Rules

- A command belongs in `empiric` only if files and the usual tools cannot do
  the job: it has to understand what a graph means, or run it. So there is no
  `empiric node cat`: `cat nodes/y.pbtxt` is enough. Nor is there
  `empiric node ls`: a scope is a directory and a node is a file, so `ls` and
  `find` list them, and `grep -rl 'op: "Placeholder"' nodes/` finds the nodes
  of an op. For a table of what files do not tell, such as the type of an
  output, run `node show -o` on the files `find` returns:
  `empiric node show -o file,op,type,shape $(find nodes -name '*.pbtxt')`.
- The commands form a tree by what they work on, and the `--help` of each level
  lists the next: `empiric node` has the commands for a node file. A group
  called without a command prints its help.
- The root's `--help` has two blocks, like docker's: `Common Commands:`, the
  most used commands, then `Management Commands:`, the groups. A common
  command is a command of a group that is also added to the root by the same
  function, in `main.cc`: `empiric show` is `empiric node show`, with the same
  options, help and result, and its errors and `Usage:` show the path it was
  called with. It has no code of its own, so the two can never differ. The
  common commands are those of `empiric node` except `run`: `show`, `mk`, `ch`
  and `rm`, in this order, by frequency of use, as in docker: the read-only
  one first and the destructive `rm` last, and in the same order in
  `empiric node --help`, after `run`. `run` exists only under `node`. Commands
  of other groups stay in their groups, since a name at the root would be
  taken for every future command. A node file runs as `empiric node run`, its
  shebang. The groups are ordered by what they work on: `node`, `fn`, `mount`,
  `board`, then `op`, which needs no mount. The commands of a group are listed
  under `Commands:`.
- `-v` and `--color` belong to the root, and can also be given after a
  command, which passes on what it does not recognize.
  `--color[=auto|always|never]` colors a command's output by the role of each
  piece, see [src/lib/style/](../../lib/style/README.md): `auto`, the default,
  colors on a terminal without `NO_COLOR`. A piece is colored by what it is,
  the same in every command (see the table in
  [src/lib/style/](../../lib/style/README.md)): a label (of a field, an
  attribute, a column or a section) is left uncolored; every value is bright
  blue; `-` is faint; `up` is bold green; `dead`, a missing kernel and steps
  out of order are bold red; in `op show` the op, its title, is bold, and in
  its signature the argument names are labels, their types are values, and
  `(`, `,`, `)`, `->` are faint. An error is red and its `hint:` cyan; red and
  yellow are only for what is wrong. The trees of `node show` keep their own
  colors for now: branches and marks faint, files blue, ops magenta, types
  cyan. A command's note on stderr, `empiric note: ...`, for example that a
  mount is already up, comes from `log::Note()`: always shown, uncolored, with
  its `hint:` in cyan. `mount down` and `board down` color the pid they stopped
  and the path they unmounted as values. `node run` colors nothing: its names
  are labels and its values are data. With the colors removed, the text is
  identical. Output meant for scripts (`-o`, `ls`, `op show --raw`,
  `node rm --dry-run`) and the example in `op show`, a command meant to be
  copied, are never colored.
- What a node is, its fields and their `-o` names, is defined in `nodes.h`
  next to `main.cc`: `name`, `op`, `type`, `shape`, `device`, `file`,
  `comment`. The `node show` block has no `file` line, since that is the path
  given, but `-o file` prints it, for scripts.
- `empiric node show [-L <n> | -R] [--inputs] [--consumers] [--feeds]
  [-i name[=value]]... [-o field]... <node>...` prints a node and the nodes
  around it, from a single version of `graph.pbtxt`. First its fields, one
  per line like a status: `name`, `op`, `type`, `shape`, `device`, `file`,
  with `-` for none. Then its sections, each under its name and drawn as a
  tree, one node per line with its op and the type and shape its attributes
  give: `inputs`, the nodes it takes as input; `consumers`, the nodes that
  take it as input, control inputs included; `feeds`, the placeholders that
  need a value to run it. An empty section is `-`. Several nodes are
  separated by a blank line.

  ```
  name    y
  op      Mul
  type    float
  shape   -
  device  -
  comment -

  inputs
  ├─ nodes/x.pbtxt  Placeholder float
  └─ nodes/w.pbtxt  Const float

  consumers
  -

  feeds
  └─ nodes/x.pbtxt  Placeholder float
  ```

  One command replaces what used to be `inputs`, `consumers`, `feeds` and
  `graph`: they come from the same data, so they are shown the same way and
  controlled by the same options.
- `comment` is the node's comment, the `#` lines at the top of its file, each
  line on its own line of the block, aligned with the values; `-` for none.
  It says why the node exists, which the other fields cannot. `-o comment`
  prints only its first line, so each node stays on one line.
- `--inputs`, `--consumers` and `--feeds` show only those sections, without
  the fields. `-L <n>` shows that many levels of inputs and consumers, 1 by
  default, and a node with more levels below ends in `…`; `-R` shows them
  all. It is not `--depth`: `-L` comes from `tree`. These are graphs, not
  trees: a node already shown appears as `nodes/x.pbtxt (↑)` and is not
  expanded again, so every node and every edge appears once. An input from a
  non-first output is `nodes/x.pbtxt:1`, and a control input is
  `^nodes/x.pbtxt`.
- `feeds` walks through all inputs, control inputs included, as a run does,
  regardless of `-L`. An output given with `-i, --input`, in the
  `empiric node run` syntax, has a value: it is shown as `(fed)` in `inputs`
  and not expanded, and anything only it needs is not a feed. A
  `PlaceholderWithDefault` needs no value: its default is walked instead.
- `-o <field>` prints field values separated by tabs, one line per node, for
  scripts, like `-o` of a status: the node itself, or, when a section is
  given, the nodes of that section, each once. So
  `cat $(empiric node show -R --inputs -o file nodes/y.pbtxt)` prints the
  text of all its inputs.
- A node in a function body is shown among the nodes of that body; the
  function's arguments have no files and are not listed as inputs. The
  neighborhood of a node comes from [src/lib/walk/](../../lib/walk/README.md),
  which `node run` uses too.
- `empiric node rm [-r] [--dry-run] <node>...` removes node files. Plain `rm`
  of a node that others use only reports `Device or resource busy`, and
  empiricd logs the reason; `node rm` explains it up front, from a single
  version of `graph.pbtxt`: it lists the files of the nodes that refer to it
  through an input, a control input or a colocation (`_class: "loc:@x"`), as
  empiricd counts them, followed by `hint: -r removes them too`. In that case
  it removes nothing, and likewise when a node is not in the graph. Nodes named
  together are removed together.
- `--recursive` also removes the nodes that refer to them, and the nodes that
  refer to those, each after the nodes that refer to it, with one `unlink`
  each; `--dry-run` prints the files in that order. If empiricd still refuses
  one, the graph changed after the check: the command then points to the log,
  and the files before it are already gone.
- `empiric node mk <node> <op> [-i input]... [--attr name=value]...
  [--device device] [-c line]... [--dry-run] [--mkdir]` creates a node file in
  `nodes/` without writing its text by hand. Writing a file can only report an
  errno, and empiricd logs the reason; `mk` explains the reason itself: it
  builds the `NodeDef`, checks it against a single version of `graph.pbtxt` the
  way empiricd does (`definition::Put()`, then `Checked::Extend()`), and
  prints the error for a refused node, writing nothing. A node that passes is
  written as TensorFlow completes it, with the attributes it infers, such as
  `T` and `N` of `AddN` from the inputs; `--dry-run` prints that text instead.
- `mk`, `ch` and `rm` also accept a node in a function body,
  `library/<f>/nodes/<name>.pbtxt`, checked the way empiricd checks a body:
  the whole graph, plus the function through a call of its own. In a body:
  - an input is written as in the graph, `-i mul`, `-i mul:1`, and converted
    to body form, `mul:z:0`, using the outputs of `mul`'s op
    (`attr::BodyInput()`); an argument, `-i x`, and `mul:z:0` stay as they are;
  - TensorFlow infers no attributes in a body, so `mk` and `ch` infer them the
    way TensorFlow does in a graph (`attr::InferInBody()`): a type from an
    input's type, taken from the signature or from the node it comes from,
    and `N` from the number of inputs;
  - the text has no shebang, like every body file;
  - `rm` removes nodes of one area at a time, and a node in its function's
    `ret` stays, even with `-r`, since no node takes the `ret` as input; the
    error names the function's file;
  - a function the graph does not have is an error, with the hint
    `mkdir library/<f> makes it`.
- A node's op may be a function of the graph, such as `SquareOf` in
  `example/square.pbtxt`: its signature serves as its `OpDef`
  (`attr::OpDefOf(op, graph)`).
- An `--attr` value is parsed by [src/lib/attr/](../../lib/attr/README.md),
  according to the attribute's type in the `OpDef`: `T=float`, `N=2`,
  `shape='[? 3]'`, `value='[1 2]'`, a list as `[a b]`, and anything else as an
  `AttrValue` in braces. A tensor without a `dtype` gets a type guessed from
  its text, the way Python does it, and `dtype` is set as well.
- `-c, --comment` gives the node's comment, one line per `-c`, with `''` for
  an empty line: the `#` lines at the top of its file, after the shebang, as
  `node show` displays them. One line per option, as with `-i`, so a line is
  never mistaken for the node, and two lines do not need `$'a\nb'`.
- `--dry-run` prints the text as the file will read afterwards: the shebang,
  a blank line, the comment, the node.
- `mk` does not replace an existing node. A missing scope is an error that
  says `--mkdir makes it`; `--mkdir` (`-m`) creates the scopes, as
  `mkdir -p` does, after the check, so a refused node creates none. empiricd
  removes the `.keep` NoOps that `mkdir` created once the node is written,
  since the node keeps its scopes alive. If the write fails, the scopes are
  removed again.
- An op unknown to TensorFlow is refused like a refused node, with exit code
  1, listing ops with similar names: `no op matmul in TensorFlow`,
  `hint: did you mean MatMul?`.
- A tensor without a `dtype` is int32 when its text has integers, as in
  Python, which is a trap in a float graph: `mk` notes it on stderr,
  `empiric note: c is int32, guessed from the value`, then
  `hint: --attr dtype=float makes it float`, and still creates the node.
- Inputs that disagree on a type are reported by name, before TensorFlow would
  report it with its whole `OpDef`: `m: inputs disagree on T: p is float, c is
  int32`, followed by how to fix the input at fault: for a `Const` (blamed
  before a placeholder, since its type was only guessed), `hint: empiric node ch
  nodes/c.pbtxt -a dtype=float`; for the output of an op without a `dtype`, a
  `Cast`. `ch --attr dtype=float` on a `Const` converts its value too.
- `empiric node ch <node> [-i n=input]... [--add-input input]...
  [--rm-input n]... [--attr name=value]... [--rm-attr name]...
  [--device device] [-c line... | --rm-comment] [--dry-run]` changes fields of
  a node file and keeps everything else, including its comment, checked the
  way `mk` checks a node, by `definition::CheckPut()`. Input indexes start at
  0; `--input` replaces by the indexes as they were before the change, then
  `--rm-input` removes, then `--add-input` appends.
- `-c, --comment` replaces the node's comment, one line per `-c`, as with
  `mk -c`; `--rm-comment` removes it, and is an error for a node without one,
  like `--rm-attr` for an attribute the node does not have. Using both at once
  is an error. Without either, the comment stays. The comment is the one field
  that a `sed` on the file easily gets wrong: it is the `#` lines at the top,
  after the shebang and the blank line.
- Changing the inputs drops the attributes TensorFlow infers from them
  (`attr::Inferred()`), such as `T` and `N`, unless `--attr` sets them, so
  `--add-input` on an `AddN` with two inputs makes `N` 3. `--rm-attr` restores
  an attribute's default. A tensor is parsed with the node's `dtype`: another
  type needs `--attr dtype=...` alongside it.
- `ch` does not create a node and does not change its op: use `rm`, then `mk`.
- If empiricd still refuses the write of `mk` or `ch`, the graph changed after
  the check: the command then points to the log.
- A relative path gives relative paths in the output, relative to the current
  directory; an absolute one gives absolute paths.
- The commands read only the mount's files: there is no connection to
  empiricd. The mount root, the graph and its server address come from
  [src/lib/client/](../../lib/client/README.md).
- `empiric fn` works on library functions as a whole; the nodes of a body are
  handled by `empiric node`, through their files. A function is given by name,
  in the mount of the current directory, or by path, `library/f`
  (`client::LocateFunction()`). Every change is checked the way empiricd checks
  it, including the function's own check call, before a file is written;
  `--dry-run` prints the file instead.
- `empiric fn ls` prints the functions, one per line, sorted by name, as
  `name<TAB>signature<TAB>calls`: `SquareOf	(x: float) -> y: float	1`, where
  the last column is the number of callers.
- `empiric fn show <function>` prints its signature and its file, then its
  sections the way `op show` does: `ret`; `calls`, the files of its callers;
  and `body`, the files of its nodes with their ops.
- `empiric fn mk <function> [-i x:type]... [-o y:type]... [--ret y=x]...`
  creates a function: `mkdir library/<f>`, then its file. Its body is empty,
  so each output returns an argument; an output that returns nothing is
  reported as an error before TensorFlow's `Return y missing`. The name of an
  existing function or TensorFlow op is taken.
- `empiric fn mk <function> --from <scope> [--call <name>]` builds a function
  from the nodes of a scope in `nodes/`, like "extract function" in an IDE:
  inputs coming from outside the scope become its arguments, and outputs used
  outside it become its outputs, with the types TensorFlow infers, named after
  their nodes. A node named `<scope>`, or `--call`, calls it in their place,
  and the nodes outside the scope take their inputs from the call:
  `layer/n` becomes `layer`, `layer/n:1` becomes `layer:1`, `^layer/m`
  becomes `^layer`. A control input from outside the scope moves to the call.
  What a function cannot hold stays in the scope: a placeholder, a node that
  declares a resource, such as a variable, and a node that uses a reference,
  such as `Assign`; its output comes in as an argument. A node outside the
  scope that sits between two nodes of the scope is an error, since the call
  would depend on its own output. The new graph is checked as a whole and
  written at once, as `graph.pbtxt`; `--dry-run` prints the files, one line
  each for `mk`, `ch` and `rm`.
- `empiric fn ch <function> [-i x:type]... [--rm-input x]... [-o
  y:type]... [--rm-output y]... [--ret y=input]...` changes its signature and
  `ret` and keeps everything else: removals first, then additions at the end;
  removing an output also removes its `ret` entry. An input in `--ret` is
  written the way `node mk` reads one in a body: `--ret y=mul` means
  `mul:z:0`.
- `empiric fn mv <function> <name>` is an `mv` of its directory, checked
  first; its callers follow.
- `empiric fn rm [-r] [--dry-run] <function>...` removes a function together
  with its body, which `rm -r` cannot do: it would remove the body files in no
  particular order, and a node in the `ret` is held by it. It drops the
  outputs, then removes the body from the leaves up, then runs `rmdir`. A
  function that a node calls stays, and the error lists the callers' files
  with `hint: -r removes them too`; `-r` removes them as `node rm -r` does. A
  gradient in the library can only be changed in `graph.pbtxt`.
- `empiric op` is the reference for TensorFlow as built into empiric; it needs
  no mount. Its output is meant for pipes, so its commands have no filters of
  their own: `empiric op ls | grep -i matmul`.
- `empiric op ls [-a] [-k]` prints the ops, one per line, sorted by name, as
  `name<TAB>summary`; `cut -f1` gives just the names. TensorFlow has summaries
  for few ops: the texts live in its `api_def` files, which its package does
  not ship. Internal ops, starting with `_`, are left out unless `--all` is
  given; `--kernel` keeps only ops with a CPU kernel, which an empiricd server
  can run (not `PyFunc`, which needs Python).
- `empiric op show [--raw] <Op>` prints one op: its signature,
  `AddN(inputs: N * T) -> sum: T`, its summary and description if any, its
  attributes with their types, allowed values, minimum and default, the
  devices it has kernels for, and an `empiric node mk` command that creates a
  node of this op, with an `-a` for each attribute that has no default and is
  not inferred. An op unknown to TensorFlow is an error listing similar names,
  as in `node mk`, using the same `attr::OpDefOf()`. `--raw` prints its `OpDef`
  instead.
- Everything a command shows about one object has one form, in `node show` and
  `op show` alike: first its fields, a name and a value, with the names in a
  column as wide as the longest one plus a space; then its sections, each with
  a heading on its own line, without a colon, `-` for an empty one, and a blank
  line between them. A table, as in `board inspect`, has its columns two
  spaces apart, like `docker ps`.
- `empiric mount up [--listen <host:port>] [--log-file <file>]
  [--log-level <level>] [--mkdir] source target` starts empiricd in the
  background, in its own session, with stdin from `/dev/null` and its output
  appended to the log, returns once the graph is mounted, and prints the mount
  as `mount show` does, `-o` included. If empiricd exits first, it prints what
  empiricd wrote during this start and exits with 1. It is idempotent, like
  `docker compose up`: if the same graph is already mounted at the same
  target, it is left as it is, whatever the options, and printed as if just
  started, with a note on stderr and exit code 0. A different graph at the
  target exits with 1, and so does a graph that is already mounted elsewhere:
  two empiricd processes would each save their own copy and lose each other's
  edits. The hint names the existing mount, `mount down`, and making a copy of
  the graph, which gets its own logdir. empiricd refuses it too, with a lock.
  It prints `empiricd <pid>: <graph> at <dir>, <server>, log <file>`.
- Its arguments and options mirror those of empiricd, declared again in
  `empiric_mount_up.h` rather than shared between the commands: `source
  target`, and `--listen` with the same default, which empiricd checks too.
- `--listen` of `mount up` and `board up` uses one syntax, from
  [src/lib/endpoint/](../../lib/endpoint/README.md): `<host>:<port>`,
  `<host>` or `:<port>`, with the missing part taken from the default,
  `127.0.0.1:1561` for a mount and `127.0.0.1:6006` for a board. A port in use
  is an error; another port is never picked instead. The error names the
  process holding the port, and its `hint:` suggests the next free port as a
  `--listen` ready to use. It is checked before empiricd or TensorBoard
  starts, so the error appears on the terminal, not only in a log.
  `test/cli-mount-up-options.test.sh` checks that every empiricd option is
  present, with the same `--help` line.
- `--log-level` is empiricd's `--verbose` by name: `error`, `warning`, `info`,
  `debug` map to no flag, `-v`, `-vv`, `-vvv`. Its default is `warning`, for
  both `mount up` and `board up`, rather than empiricd's `error`: the log gets
  what goes wrong, while the terminal reports the rest, such as where the
  graph is mounted. `--verbose` is empiric's own option.
- The target must be a directory, checked before empiricd starts: a missing
  one is an error that says `--mkdir creates it`. `--mkdir` creates it,
  parents included, like util-linux `mount --mkdir`; it is never created
  without the option, so a typo in the target is an error rather than a new
  directory. `down` leaves it in place.
- `--log-file` sets the log, `<graph>.logs/empiricd.log` by default: next to
  the graph, like its logdir, so the logs of two graphs do not mix. It is an
  option, unlike the logdir, which identifies a board: a log identifies
  nothing. A directory where `<graph>.logs/` cannot be created, such as a
  read-only one, is an error with `--log-file` in its hint; another location
  is never chosen silently. Every empiricd of the graph appends to the log,
  and each one's lines start with its pid, as in syslog;
  `empiric mount show` gives the pid and the log of each mount. When a start
  fails, only the lines with that pid are printed.
- The empiricd it starts is the one next to empiric (`/proc/self/exe`):
  `make install` puts them together, and both are in `build/bin/`. So an
  empiricd from `PATH` never runs with an empiric of another version.
- A mount is identified by its target or its source, the graph, as in
  umount(8): a graph is mounted at most once, so its source identifies one
  mount. Never by the current directory: a command acts on what it is given,
  as the system commands do.
- `empiric mount down [--lazy] <target|source>` sends SIGTERM to its empiricd,
  which unmounts and exits, and returns once it has exited, waiting at most
  10 s: by then the graph is saved and the port is free. A mount whose
  empiricd has died is unmounted with `fusermount3 -u`. As with umount(8), a
  busy mount is not stopped: some process has its current directory or an open
  file in it (`/proc/<pid>/cwd` and `fd/`). The error lists those processes,
  one per line, and the hint says to `cd` out and close the files, or to use
  `--lazy`, which stops it anyway: the mount leaves the tree at once, and
  those processes are left with a directory that belongs to no mount.
  `--lazy` has no `-l`, since that is `--listen`.
- `empiric mount show [-o <field>] <target|source>` prints the mount of a
  directory or a graph as a status (see below). A mount whose empiricd has
  died is shown as `dead`, without `pid` or `listen`, so it stays visible, with
  a note on stderr and a `hint:` that `empiric mount down` unmounts it. The
  mount argument is required: `mount ls` lists them all.
- `empiric mount ls [-o <field>]` prints every empiricd mount, one per line:
  its graph, which identifies it to `mount show`, so that
  `empiric mount ls | xargs -n1 empiric mount show` works; with `-o`, the
  values of those status fields, separated by tabs, as columns. Dead mounts are
  listed too.
- A status, the same for `mount show`, `mount up`, `board show` and `board up`
  (`status.h`), is one field per line, in this order: `state` (`up` or
  `dead`), `pid`, `listen`, then the paths `graph`, `mount`, `logdir` and
  `log`; `-` for none. No line names the object itself: the user gave it to
  the command, and `mount` and `graph` identify it. Several objects, such as
  hand-started boards on one logdir, are separated by a blank line:

  ```
  state   up
  pid     19
  listen  grpc://127.0.0.1:1561
  graph   /g/graph.pbtxt
  mount   /mnt/graph
  logdir  /g/graph.events
  log     /g/graph.logs/empiricd.log
  ```

  A board has four more fields at the end, so its status shows what it runs
  with: the TensorBoard options that `board up` passes, read from its process's
  command line, or TensorBoard's defaults when not given, as for a board
  started by hand. `mount show` and its `-o` have none of these:

  ```
  samples scalars=0
  purge   true
  reload  5
  title   graph.pbtxt
  ```

  `-o <field>` prints only the values, one line per object, for scripts: a
  single command instead of a `cut` of a column. Several fields, `-o pid,log`
  or `-o pid -o log`, go on one line, separated by tabs. An unknown field is a
  command-line error.

  With `--color`, labels stay uncolored, values are bright blue, `state` is
  bold green when `up` and bold red when `dead`, and `-` is faint; the columns
  line up the same once the colors are removed. `-o` values and the lines of
  `ls` are data and never colored. The note about a dead mount on stderr is
  uncolored, and its `hint:` is cyan.
- Which mounts exist is read from `/proc`, through
  [src/lib/mounts/](../../lib/mounts/README.md): no pid file, no state of our
  own.
- `empiric board` manages TensorBoard on this machine, as a separate process
  independent of mounts: it outlives a mount, and one board may show many
  logdirs. Which boards exist is read from `/proc`, as for mounts: the
  `tensorboard` processes, by their `--logdir`, `--port` and `--host`. There
  is no pid file; a TensorBoard started by hand counts as a board too.
- A board is identified like a mount, by its target or its source, and shows
  the graph's logdir, `<graph>.events/` next to the graph. So a graph
  identifies its board even when it is not mounted, or no longer exists. A
  directory that is not a mount is an error: it has no graph. There is no port
  argument: a board belongs to a graph.
- `empiric board up [--listen <host:port>] [--log-file <file>]
  [--log-level <level>] [-o <field>]... [--samples plugin=n]...
  [--purge <bool>] [--reload seconds] [--title title] <target|source>` starts
  the `tensorboard` found in `PATH` in the background, in its own session,
  with its output appended to `<graph>.logs/tensorboard.log` by default, next
  to the empiricd log. `--log-level` works as in `mount up`, mapped to
  TensorBoard's `--verbosity` (absl.logging), `-2` to `1`, and to
  `TF_CPP_MIN_LOG_LEVEL`, `2` to `0`, for the TensorFlow C++ code it loads. Its
  banner, `TensorBoard … at …`, is a plain print, shown at every level. The
  command returns once the board answers, and prints the board as
  `board show` does, `-o` included: `-o listen` prints just the address, for a
  pipe. A missing graph file is an error; the logdir is created if needed. If
  a board is already running on that logdir, it is not started again: it is
  printed, with a note on stderr. It listens on `127.0.0.1:6006` unless
  `--listen` says otherwise, as for `mount up`: use `--listen 0.0.0.0` to
  reach it from outside a container. If TensorBoard exits first, the command
  prints what TensorBoard wrote and exits with 1.
- The TensorBoard options that `board up` passes, each with TensorBoard's own
  default except the title. They are rarely used, so they have long names
  only, and come last in `--help`, after `-o`:

  | Option | TensorBoard option | Default |
  |---|---|---|
  | `--samples <plugin=n>`, `a,b` meaning `a` and `b` | `--samples_per_plugin` | none: 1000 points per scalar tag; `scalars=0` keeps all |
  | `--purge <bool>` | `--purge_orphaned_data` | `true`: a writer that restarts from an earlier step drops the points after it |
  | `--reload <seconds>` | `--reload_interval` | `5` |
  | `--title <text>` | `--window_title` | the graph's file name, `graph.pbtxt`: with boards of several graphs open, the browser tab tells them apart |

  Other TensorBoard options are not passed: an empiric board serves one
  logdir, its graph's, on one address.
- `empiric board show [-o <field>] <target|source>` prints the board on a
  graph's logdir as a status (see above): `listen` is where it listens, as
  configured, `http://127.0.0.1:6006`; `graph` is the graph of its logdir, and
  `mount` is that graph's mount, `-` when it is not mounted. A board is
  always `up`: one that has exited is no longer a board. No board is an error,
  `<graph>: no board of tensorboard`, as in `board down`.
- `empiric board ls [-o <field>]` prints every board, one per line, like
  `mount ls`: the graph of its logdir, or `-` for a logdir that belongs to no
  graph, such as a TensorBoard started by hand; `-o logdir` shows which.
- `empiric board down <target|source>` sends SIGTERM to the boards on the
  graph's logdir and waits for them to exit.
- `empiric board inspect [-o <field>]... [--run <run>]... [--tag <tag>]...
  <target|source>` prints the tags of the events in the graph's logdir, one
  per line, read directly from the files by
  [src/lib/events/](../../lib/events/README.md): no board and no HTTP, so a
  script or an agent can see what a run wrote without a browser. It is a
  table with a header, each column as wide as its values:

  ```
  run      tag    kind     points  steps  from  to    last      min       max       disorder
  graph    -      graph    134     133    0     133   -         -         -         1
  minutes  price  scalars  1440    1440   0     1439  94598.95  93000.48  95106.81  0
  ```

  `points` counts all points, not the sample a board keeps (1000 for
  scalars); `steps` counts distinct steps, as `tensorboard --inspect` does: a
  board shows one point per step, so fewer steps than points means some points
  are not shown. `from` and `to` are the lowest and highest step; `last`,
  `min` and `max` are a scalar's values, in their shortest round-trip form,
  including `nan`, with NaN ignored for `min` and `max`; `disorder` counts the
  points whose step is lower than the previous point's, as a restarted writer
  produces them, and a board purges them. It does not use
  `tensorboard --inspect`, which counts by kind rather than by tag, reports no
  values, and starts Python.
- `-o` prints field values separated by tabs, without the header; `--run` and
  `--tag` keep only those runs and tags, and an empty result is an error.
- `empiric node run <node> [--input name=value]... [--output name[=@file]]...`
  runs a node of `nodes/` on the mount's server, as described in the run flow
  of ARCHITECTURE.md: it reads a single version of `graph.pbtxt`, opens its own
  session at the address in `.empiric/server`, and prints the node's outputs,
  then those of `--output`. A single output is printed as just its value;
  several are printed as `<name>:<n> = <value>`. A node without outputs runs
  and prints nothing.
- A node file starts with `#!/usr/bin/env -S empiric node run`, so
  `./y.pbtxt --input x=3` means `empiric node run ./y.pbtxt --input x=3`;
  empiric must be in `PATH`.
- Names are written like `NodeDef` inputs: `x` means all outputs of `x`
  (`x:0` for `--input`), `x:1` means one output, and `^x` runs `x` and prints
  nothing.
- `--output x:1=@file` writes the output to a file instead of printing it, in
  a format chosen by the extension
  ([src/lib/tensor/](../../lib/tensor/README.md)): `.npy`, the NumPy format,
  for `np.load("x.npy")`; `.pb`, a `TensorProto` as `SerializeTensor` writes
  it, for `tf.io.parse_tensor`, which supports any type, strings included. An
  output of the node itself that goes to a file is not printed either: one
  value, one place; the remaining outputs are printed as if there were no
  files. An output may go to several files. A file takes one output: `x` with
  several outputs is an error that suggests `x:0`. Strings cannot go to
  `.npy`, since their elements have no fixed size.
- An `--input` value is text in the format of
  [src/lib/tensor/](../../lib/tensor/README.md), of the type of the output it
  feeds: `x=3`, `x=1,2,3`, `x='[[1 2] [3 4]]'`, `x=@file`, or `x=@-` for
  stdin. In zsh, brackets need quotes. A `.npy` or `.pb` file is not parsed as
  text: its tensor is read as is, as written by `--output x=@file`, `np.save`,
  `tf.io.serialize_tensor` or `tf.make_tensor_proto`. It must have the type of
  the output it feeds, since a run does not convert it: an error like
  `x takes float` says so. So a value saved once, such as a batch from an
  iterator, can be fed again and again without advancing the iterator.
- A TensorFlow error is reduced to its message, cleaned up by `tf::Clean()`,
  followed by a `hint:` line for the most common errors. For a placeholder
  without a value, it suggests an `--input` for each placeholder the run needs
  that `--input` does not provide, as `empiric node show --feeds` finds them,
  with its type and its shape when known:
  `hint: --input x=<float> --input k=<int32 [? 3]>` (TensorFlow reports only
  the first). For a variable without a value, it names the node that sets it,
  an `Assign` or `AssignVariableOp` of it: `hint: v has no value yet: run
  nodes/v/assign.pbtxt first, it sets it`.
- A TensorFlow error, such as a placeholder without a value, exits with 1; an
  invalid name or value exits with 2, like an invalid command line.
- `kill` stops the process, and the server stops its step: the gRPC connection
  closes, and the server cancels the call and its step, logging
  `Step ... cancelled` in the empiricd log (`test/run-kill.test.sh`).
- The session is a different matter: a TensorFlow server keeps a session until
  its client closes it, and never garbage-collects the sessions of a client
  that is gone (`GrpcServer` creates its master with `session_gc_seconds` 0).
  So on `SIGINT`, `SIGTERM` or `SIGHUP` (Ctrl+C, `kill`, closing a terminal)
  the run closes its session, then dies from the signal, with the shell's exit
  code: 130, 143, 129. A second signal ends it at once, in case the server
  does not answer. One thread waits for these signals, and all other threads,
  TensorFlow's included, keep them blocked (`test/run-signal-closes.test.sh`).
- `SIGKILL` or a crash leaves the session and its graph on the server until
  empiricd stops, just as `kill -9` leaves a lock file behind.
- `--debug[=<mode>]` writes a summary of each tensor of the run for
  TensorBoard's Debugger V2 tab, to the root of the mount's logdir, where
  `empiric board up` shows it; each run is a separate graph there, and the
  runs of all empiricd processes of the graph form a single plugin run. The
  modes are TensorFlow's `TensorDebugMode` values: `no-tensor`, `curt-health`,
  `concise-health`, `full-health` (the default: counts of NaN, ±Inf, zeros and
  signs, which the plugin's alerts need) and `shape`. The mode must follow
  `=`, since the next argument is the node. Debug ops are added only to this
  run's own graph, for the outputs of the nodes it runs; `graph.pbtxt` does not
  change. How this works, and why there is no `full-tensor`, is explained in
  [src/lib/tfdbg/](../../lib/tfdbg/README.md).
- `--stat[=<mode>]` prints a summary of each output instead of its value, one
  line per output, using the same probes as `--debug`
  ([src/lib/probe/](../../lib/probe/README.md)): the probe follows the output
  in the run's graph, and the run fetches its summary, so a tensor of a million
  values arrives as a few numbers. The modes are those of `--debug` except
  `no-tensor`, which summarizes nothing, plus our own `numerics`, the default:
  `type`, `shape`, `size`, then `min`, `max` and `mean` of the non-NaN values,
  and the counts `nan` and `inf`:

  ```
  market/sigma:0  type double  shape [9900]  size 9900  min 0.0014  max 0.96  mean 0.17  nan 0  inf 0
  ```

  An output sent to a file, `-o x=@file`, is written in full, not summarized.
  An output the mode does not accept, such as a string for `numerics`, is
  reported as `type string  no sum of numerics`, and its node still runs, as a
  target: an iterator advances just as without `--stat`. The line format is in
  `stat.h`.
- An input `x`, `x:1` or `^x` refers to the node `x`. In a function body,
  `mul:z:0` refers to the node `mul`, and an argument has no file, so it is
  left out.
- Names and paths come from [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/definition/](../../lib/definition/README.md), as in empiricd.
- `main.cc` is the router: it builds the command tree, one call per command,
  parses the command line and turns errors into exit codes: 0 for success, 1
  for a command error (such as a file that is not a node), 2 for an invalid
  command line.
- One command per header in `commands/`: `empiric_<group>_<command>.h` with a
  single function `Empiric<Group><Command>(CLI::App& group)` that adds the
  command and its callback, where the work is done, to the given parent, and
  returns it, so that `main.cc` can also add it to the root and set its group.
  `empiric node show` is `empiric_node_show.h` with `EmpiricNodeShow()`. A
  group is `empiric_<group>.h` with `Empiric<Group>()`, which adds the group
  and returns it for its commands; `empiric.h` is `empiric` itself.
- `commands/` holds only endpoints: a command's options and its callback. A
  small helper that only one command uses, and that does not touch the system
  (`/proc`, sockets, processes), may stay inline in the command's namespace,
  such as `empiric::board_up::Verbosity`. Anything a second command needs, or
  anything that touches the system, moves out:
  - to [src/lib/](../../lib/README.md), as a module, when it is about the
    graph, a mount, a board, a process or the system, such as `lib/boards`
    and `lib/spawn`;
  - next to `main.cc`, in `src/cmd/empiric/`, when it belongs to the `empiric`
    interface only, such as `status.h` (the status format and its `-o`),
    `nodes.h` (node fields and their `-o`) and `stat.h` (the
    `node run --stat` line). `make` builds its `.cc` into `empiric`; a command
    includes it as `"../status.h"`.
- A command's option values live in `std::shared_ptr`s held by its callback,
  so they live as long as the command. Options shared by every command, when
  there are any, will go in a `Context` in `empiric.h`, filled by `Empiric()`
  and passed to each command.
- A command throws on error; it never prints to stderr itself.
