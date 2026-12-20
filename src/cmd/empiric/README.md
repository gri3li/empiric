# src/cmd/empiric/

## Purpose

The client of a mount of [empiricd](../empiricd/README.md): what files alone do
not give.

## Subfolders

- `commands/` — the commands, a header per command: the endpoints only.

## Rules

- A command is in `empiric` only if files and the usual tools do not do it:
  it knows what a graph means, or runs it. So there is no `empiric node cat`:
  `cat nodes/y.pbtxt` is enough. Nor `empiric node ls`: a scope is a
  directory and a node a file, so `ls` and `find` list them, and
  `grep -rl 'op: "Placeholder"' nodes/` finds the nodes of an op. A table of
  what files do not tell, the type of an output, is `node show -o` of the
  files `find` gives:
  `empiric node show -o file,op,type,shape $(find nodes -name '*.pbtxt')`.
- The commands are a tree by what they work on, and `--help` of each level
  lists the next: `empiric node` has the commands on a node file. A group
  without a command prints its help.
- `--help` of the root has two blocks, as docker's: `Common Commands:`, the
  commands used most, then `Management Commands:`, the groups. A common
  command is a command of a group, added to the root too by the same
  function, in `main.cc`: `empiric show` is `empiric node show`, with the same
  options, help and result, and its errors and `Usage:` name the path it was
  called by. No code of its own, so the two never differ. They are
  the commands of `empiric node` but `run`: `show`, `mk`, `ch` and `rm`, in
  this order, by use, as docker's: what looks first, `rm`, which loses,
  last, and in `empiric node --help` alike, after `run`. `run` is of `node`
  only. A command of another group stays in it, as a name at the root is
  taken for every command after. A node file runs as `empiric node run`,
  its shebang. The groups are in the order of what they work on: `node`,
  `mount`, `board`, then `op`, which needs no mount. The commands of a group
  are under `Commands:`.
- `-v` and `--color` are of the root, and given after a command too, which
  passes on what it does not know. `--color[=auto|always|never]` colors what
  a command prints by the role of each piece, of
  [src/lib/style/](../../lib/style/README.md): `auto`, the default, on a
  terminal without `NO_COLOR`. A piece is painted by what it is, the same in
  every command (the table of [src/lib/style/](../../lib/style/README.md)):
  a label, of a field, an attribute, a column or a part, as it is; a value
  bright blue, every value alike; `-` faint; `up` bold green, `dead`, no
  kernel and a disorder of steps bold red; the op of `op show` bold, its
  title, and in its signature the names of the arguments labels, their
  types values, and `(`, `,`, `)`, `->` faint. An error is red and its `hint:` cyan; red and yellow are of what is
  wrong only. The trees of `node show` keep their own colors for now:
  branches and marks faint, files blue, ops magenta, types cyan. A note of a
  command on stderr, `empiric note: ...`, as that a mount is up already, is
  of `log::Note()`: always shown, of no color, its `hint:` cyan. `mount down`
  and `board down` paint the pid they stopped and the path they unmounted,
  values. `node run` paints nothing: its names are labels, its values data.
  Cut the colors, and the text is the same. What is for a script, `-o`,
  `ls`, `op show --raw`, `node rm --dry-run`, and the example of `op show`,
  a command to copy, are never painted.
- What a node is, its fields and their `-o`, is in `nodes.h` next to
  `main.cc`: `name`, `op`, `type`, `shape`, `device`, `file`, `comment`.
  The block of `node show` has no `file`: it is the path given, and
  `-o file` gives it, for a script.
- `empiric node show [-L <n> | -R] [--inputs] [--consumers] [--feeds]
  [-i name[=value]]... [-o field]... <node>...` prints a node and the nodes
  around it, from one version of `graph.pbtxt`: its fields, a field a line
  as a status, `name`, `op`, `type`, `shape`, `device`, `file`, `-` for none;
  then its parts, each under its name, drawn as a tree, a node a line with
  its op and the type and shape its attributes tell: `inputs`, the nodes it
  takes; `consumers`, the nodes that take it, a control input too;
  `feeds`, the placeholders a run of it needs a value for. A part with no
  node is `-`. More nodes are apart by an empty line.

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

  One command for what were `inputs`, `consumers`, `feeds` and `graph`:
  they are of the same data, so they are shown alike, and set by the same
  options.
- `comment` is the comment of the node, the lines of `#` at the top of its
  file, each line of it a line of the block, under the column of the values;
  `-` for none. It is why the node is there, which the other fields cannot
  tell. `-o comment` gives its first line, so a node stays a line.
- `--inputs`, `--consumers` and `--feeds` show only those parts, without
  the fields. `-L <n>` shows that many levels of inputs and consumers, 1 by
  default, and a node with more below ends in `…`; `-R` shows them all.
  Not `--depth`: `-L` is of `tree`. They are a graph, not a tree: a node
  shown before is `nodes/x.pbtxt (↑)` and is not opened again, so every node
  and every edge is there once. An input of another output is
  `nodes/x.pbtxt:1`, a control input `^nodes/x.pbtxt`.
- `feeds` goes through all the inputs, control inputs too, as a run does,
  whatever `-L`. An output given with `-i, --input`, in the form of
  `empiric node run`, has a value: it is `(fed)` in `inputs`, not opened,
  and what only it needs is no feed. A `PlaceholderWithDefault` needs no
  value: its default is gone through.
- `-o <field>` prints the values of fields, apart by a tab, a line per
  node, for a script, as `-o` of a status: the node itself, or with a part
  given the nodes of that part, each once. So
  `cat $(empiric node show -R --inputs -o file nodes/y.pbtxt)` gives the
  text of all its inputs.
- A node of the body of a function is shown among the nodes of that body;
  its arguments have no file and are no inputs. What is around a node is of
  [src/lib/walk/](../../lib/walk/README.md), which `node run` uses too.
- `empiric node rm [-r] [--dry-run] <node>...` removes node files. `rm`
  of a node that others take tells only `Device or resource busy`, and
  empiricd logs why; `node rm` tells it first, from one version of
  `graph.pbtxt`: the files of the nodes that refer to it, by an input, a
  control input or a colocation (`_class: "loc:@x"`), as empiricd counts
  them, then `hint: -r removes them too`. It removes nothing then, nor when a
  node is not in the graph. Nodes named together go together.
- `--recursive` removes the nodes that refer to them too, and theirs, each
  after those that refer to it, one `unlink` each; `--dry-run` prints the
  files in that order. If empiricd refuses one anyway, the graph changed
  after the check: then it points to the log, and the ones before are gone.
- `empiric node mk <node> <op> [-i input]... [--attr name=value]...
  [--device device] [-c line]... [--dry-run] [--mkdir]` makes a node file of `nodes/` without its
  text by hand. A write of a file tells only an errno, and empiricd logs why;
  `mk` tells why itself: it builds the `NodeDef`, checks it against one
  version of `graph.pbtxt` as empiricd does (`definition::Put()`, then
  `Checked::Extend()`), and prints the error of a refused node, with nothing
  written. A checked node is written as TensorFlow completes it, with the
  attributes it infers, such as `T` and `N` of `AddN` from the inputs;
  `--dry-run` prints that text instead.
- `mk`, `ch` and `rm` take a node of the body of a function too,
  `library/<f>/nodes/<name>.pbtxt`, checked as empiricd checks a body: the
  whole graph, and the function by a call of its own. There:
  - an input is written as in the graph, `-i mul`, `-i mul:1`, and becomes
    the form of a body, `mul:z:0`, by the outputs of the op of `mul`
    (`attr::BodyInput()`); an argument, `-i x`, and `mul:z:0` stay;
  - TensorFlow infers no attribute in a body, so `mk` and `ch` infer them as
    it does in a graph (`attr::InferInBody()`): a type from the type of an
    input, of the signature or of the node it is of, and `N` from the count
    of the inputs;
  - the text has no shebang, as the file of a body;
  - `rm` removes nodes of one area at a time, and a node in the `ret` of its
    function stays, with `-r` too: no node takes the `ret`; the error names
    the file of the function;
  - a function the graph has not is an error, `mkdir library/<f> makes it`.
- The op of a node may be a function of the graph, as `SquareOf` of
  `example/square.pbtxt`: its signature is its `OpDef`
  (`attr::OpDefOf(op, graph)`).
- A value of `--attr` is read by [src/lib/attr/](../../lib/attr/README.md),
  by the type of the attribute in the `OpDef`: `T=float`, `N=2`,
  `shape='[? 3]'`, `value='[1 2]'`, a list as `[a b]`, anything else as an
  `AttrValue` in braces. A tensor of no `dtype` gets a type guessed from its
  text, as Python does, and sets `dtype` too.
- `-c, --comment` gives the comment of the node, a line an `-c`, `''` an
  empty one: the lines of `#` at the top of its file, after the shebang, as
  `node show` tells them. One line an option, as `-i`, so that a line is
  never taken for the node; and no `$'a\nb'` is needed for two.
- `--dry-run` prints the text as the file reads after: the shebang, an
  empty line, the comment, the node.
- `mk` does not replace a node. A scope that is not there is an error that
  says `--mkdir makes it`; `--mkdir` (`-m`) makes the scopes, as
  `mkdir -p`, after the check, so a refused node makes none. empiricd removes
  the NoOps `.keep` that `mkdir` made when the node is written: the node
  keeps its scopes. If the write fails, the scopes go again.
- An op TensorFlow does not know is refused as a node is, exit 1, with the
  ops near its name: `no op matmul in TensorFlow`, `hint: did you mean
  MatMul?`.
- A tensor of no `dtype` is int32 when its text has integers, as in Python,
  and a trap in a graph of floats: `mk` notes it on stderr,
  `empiric note: c is int32, guessed from the value`, then
  `hint: --attr dtype=float makes it float`, and still makes the node.
- Inputs that disagree on a type are told by their names, before TensorFlow
  would tell it with its whole `OpDef`: `m: inputs disagree on T: p is float,
  c is int32`, then how to change the one at fault: a `Const` before a
  placeholder, as its type is guessed, with `hint: empiric node ch
  nodes/c.pbtxt -a dtype=float`; the output of an op with no `dtype` with a
  `Cast`. `ch --attr dtype=float` of a `Const` converts its value too.
- `empiric node ch <node> [-i n=input]... [--add-input input]...
  [--rm-input n]... [--attr name=value]... [--rm-attr name]...
  [--device device] [-c line... | --rm-comment] [--dry-run]` changes fields
  of a node file and keeps the rest, its comment too, checked as `mk` checks a node, by
  `definition::CheckPut()`. An index of an input is 0 for the first;
  `--input` replaces by the indexes before the change, then `--rm-input`
  removes, then `--add-input` adds at the end.
- `-c, --comment` gives the node a comment in place of its own, a line an
  `-c`, as `mk -c`; `--rm-comment` removes it, an error for a node with
  none, as `--rm-attr` of an attribute it has not. Both at once is an
  error. Without them the comment stays. A comment is the one field a
  `sed` of the file gets wrong easily: it is the lines of `#` at the top,
  after the shebang and its empty line.
- A change of the inputs drops the attributes TensorFlow infers from them
  (`attr::Inferred()`), such as `T` and `N`, unless `--attr` gives them, so
  `--add-input` to an `AddN` makes `N` 3. `--rm-attr` gives an attribute its
  default back. A tensor is read by the `dtype` of the node: another type
  needs `--attr dtype=...` with it.
- `ch` does not make a node and does not change its op: `rm`, then `mk`.
- If empiricd refuses the write of `mk` or `ch` anyway, the graph changed
  after the check: then it points to the log.
- A relative path gives relative paths, from the current directory; an
  absolute one gives absolute paths.
- The commands read the files of the mount only: no connection to empiricd.
  The root of the mount, the graph and the address of its server are of
  [src/lib/client/](../../lib/client/README.md).
- `empiric fn` has the functions of the library as wholes; the nodes of a
  body are of `empiric node`, by their files. A function is named by its
  name, in the mount of the current directory, or by its path, `library/f`
  (`client::LocateFunction()`). Each change is checked as empiricd checks
  it, the function by a call of its own too, before a file is written;
  `--dry-run` prints the file instead.
- `empiric fn ls` prints the functions, one per line, by name, as
  `name<TAB>signature<TAB>calls`: `SquareOf	(x: float) -> y: float	1`, the
  count of what calls it.
- `empiric fn show <function>` prints its signature, the file of it, then
  its parts as `op show` does: `ret`, `calls`, the files of what calls it,
  and `body`, the files of its nodes with their ops.
- `empiric fn mk <function> [-i x:type]... [-o y:type]... [--ret y=x]...`
  makes one: `mkdir library/<f>`, then its file. Its body is empty, so an
  output returns an argument; one that returns nothing is an error before
  TensorFlow's `Return y missing`. A name of a function or of an op of
  TensorFlow is taken.
- `empiric fn mk <function> --from <scope> [--call <name>]` makes it of the
  nodes of a scope of `nodes/`, as "extract function" of a program: the
  inputs from out of the scope are its arguments, the outputs taken out of
  it its outputs, with the types TensorFlow infers, named by their nodes;
  a node `<scope>`, or `--call`, calls it in their place, and the nodes out
  of the scope take the call: `layer/n` is `layer`, `layer/n:1` `layer:1`,
  `^layer/m` `^layer`. A control input from out of the scope goes to the
  call. What a function cannot hold stays in the scope: a placeholder, a
  node that declares a resource, as a variable, and a node of a reference,
  as `Assign`; its output comes in as an argument. A node out of the scope
  between two of it is an error, as the call would take its own output.
  The new graph is checked whole and written at once, as `graph.pbtxt`;
  `--dry-run` prints the files, `mk`, `ch` and `rm` a line each.
- `empiric fn ch <function> [-i x:type]... [--rm-input x]... [-o
  y:type]... [--rm-output y]... [--ret y=input]...` changes its signature
  and ret and keeps the rest: removed first, then added at the end; an
  output removed takes its ret. An input of `--ret` is written as `node mk`
  reads one in a body: `--ret y=mul` is `mul:z:0`.
- `empiric fn mv <function> <name>` is `mv` of its directory, checked first:
  what calls it follows.
- `empiric fn rm [-r] [--dry-run] <function>...` removes a function with its
  body, which `rm -r` cannot: the files of a body would go in no order, and
  a node in the `ret` is held by it. It drops the outputs, then removes the
  body leaves first, then `rmdir`. A function that a node calls stays, and
  the error names their files with `hint: -r removes them too`; `-r` removes
  them as `node rm -r`. A gradient of the library is changed in
  `graph.pbtxt` only.
- `empiric op` is the reference of TensorFlow as
  empiric builds it in; it needs no mount. Its output is for pipes, so its
  commands have no filter of their own: `empiric op ls | grep -i matmul`.
- `empiric op ls [-a] [-k]` prints the ops, one per line, by name, as
  `name<TAB>summary`; `cut -f1` gives the names. TensorFlow has a summary
  for few ops: the texts are in its `api_def` files, which its package does
  not ship. The internal ops, of `_`, are left out unless `--all`;
  `--kernel` keeps the ops with a kernel for CPU, which a server of empiricd
  runs (not `PyFunc`, which needs Python).
- `empiric op show [--raw] <Op>` prints one op: its signature,
  `AddN(inputs: N * T) -> sum: T`, its summary and description when there
  are, its attributes with their types, allowed values, minimum and default,
  the devices of its kernels, and a command of `empiric node mk` that makes
  a node of it, with an `-a` for each attribute that has no default and is
  not inferred. An op TensorFlow does not know is an error with the names
  near it, as of `node mk`, from the same `attr::OpDefOf()`. `--raw` prints
  its `OpDef` instead.
- What a command shows of one thing has one form, in `node show` and
  `op show` alike: its fields, a name and a value, the names in a column as
  wide as the longest and a space; then its parts, each a heading on a line
  of its own, with no colon, `-` for an empty one, a blank line between
  them. A table, as `board inspect`, has its columns two spaces apart, as
  `docker ps`.
- `empiric mount up [--listen <host:port>] [--log-file <file>]
  [--log-level <level>] [--mkdir] source target` starts empiricd in the background, in a session of its own, with stdin from
  `/dev/null` and its output appended to the log, and returns once the graph
  is mounted, and prints the mount as `mount show` does, `-o` too. If
  empiricd exits first, it prints what empiricd wrote this
  time and exits 1. It is up once, as `docker compose up`: the same graph at
  the same target, mounted already, is left as it is, whatever the options,
  and printed as by a start, with a note on stderr, exit code 0. Another
  graph at the target exits 1, and so does a
  graph mounted already: two empiricd would each save their own copy of it,
  and lose the edits of the other. Its hint names the mount, `mount down`,
  and a copy of the graph, which has a logdir of its own. empiricd refuses
  it too, by a lock. It prints
  `empiricd <pid>: <graph> at <dir>, <server>, log <file>`.
- Its arguments and options are those of empiricd, declared again in
  `empiric_mount_up.h`, not shared between the commands: `source target`,
  `--listen` with the same default, which empiricd checks too.
- `--listen` of `mount up` and `board up` is one syntax, of
  [src/lib/endpoint/](../../lib/endpoint/README.md): `<host>:<port>`,
  `<host>` or `:<port>`, the rest by default, `127.0.0.1:1561` for a mount
  and `127.0.0.1:6006` for a board. A port in use is an error, never another
  port in its place: it names the process that holds it, and its `hint:`
  gives the next free port, as `--listen` to run as it is. It is checked
  before empiricd or TensorBoard starts, so the error is on the terminal, not
  only in a log.
  `test/cli-mount-up-options.test.sh` checks that every option of empiricd
  is there, as the same line of `--help`.
- `--log-level` is `--verbose` of empiricd by name: `error`, `warning`,
  `info`, `debug` are none, `-v`, `-vv`, `-vvv`. Its default is `warning`,
  of `mount up` and `board up` alike, not the `error` of empiricd: what goes
  wrong, as the terminal tells the rest, such as where it is mounted.
  `--verbose` is of empiric itself.
- The target must be a directory, checked before empiricd starts: a missing
  one is an error that says `--mkdir creates it`. `--mkdir` creates it, its
  parents too, as `mount --mkdir` of util-linux; never without it, so that a
  typo in the target is an error, not a new directory. `down` leaves it.
- `--log-file` is the log, `<graph>.logs/empiricd.log` by default: next to
  the graph, as its logdir, so the logs of two graphs do not mix. It is an
  option, unlike the logdir, which names a board: a log names nothing. A
  directory that takes no `<graph>.logs/`, as one only for reading, is an
  error with `--log-file` in its hint, never another place in silence.
  Every empiricd of the graph appends to it, and the lines of each start with its pid, as in syslog, and
  `empiric mount show` gives the pid and the log of each mount. On a start
  that fails, only the lines of that pid are printed.
- The empiricd it starts is the one next to empiric (`/proc/self/exe`):
  `make install` puts them together, and both are in `build/bin/`. An
  empiricd of `PATH` never runs with an empiric of another version.
- A mount is named by its target or its source, the graph, as in umount(8):
  a graph is mounted once, so its source names one mount. Never by the
  current directory: a command acts on what it is told, as the commands of
  the system.
- `empiric mount down [--lazy] <target|source>` sends SIGTERM to its
  empiricd, which unmounts and exits, and returns after its end, at most
  10 s: then the graph is saved and the port free. A mount whose empiricd
  died is unmounted with `fusermount3 -u`. As umount(8), a busy mount is not
  stopped: a process has its current directory in it, or a file of it open
  (`/proc/<pid>/cwd` and `fd/`). The error lists them, a line each, and its
  hint says to cd out and close them, or `--lazy`, which stops it all the
  same: the mount leaves the tree at once, and those processes keep a
  directory of no mount. `--lazy` has no `-l`, which is `--listen`.
- `empiric mount show [-o <field>] <target|source>` prints the mount of
  a directory or a graph, as a status below. A mount whose empiricd died is
  `dead`, with no `pid` nor `listen`, so that it is seen, and a note on
  stderr, with a `hint:` that `empiric mount down` unmounts it. The mount is required:
  all of them are of `mount ls`.
- `empiric mount ls [-o <field>]` prints every mount of empiricd, a line
  each: its graph, which names it to `mount show`, so that
  `empiric mount ls | xargs -n1 empiric mount show` works; with `-o`, the
  values of those fields of a status, apart by a tab, as columns. A dead
  mount is there too.
- A status, of `mount show`, `mount up`, `board show` and `board up`
  alike (`status.h`), is a field a line, in this order: `state` (`up` or
  `dead`), `pid`, `listen`, then the paths, `graph`, `mount` and `logdir`
  and `log`; `-` for none. No line names the object: the command was given
  it, and `mount` and `graph` tell it. More objects, as boards by hand on
  one logdir, are apart by an empty line:

  ```
  state   up
  pid     19
  listen  grpc://127.0.0.1:1561
  graph   /g/graph.pbtxt
  mount   /mnt/graph
  logdir  /g/graph.events
  log     /g/graph.logs/empiricd.log
  ```

  A board has four fields more, at the end, so that its status tells what
  it runs with: the options of TensorBoard that `board up` passes, from the
  command line of its process, or the defaults of TensorBoard when not
  given, as for a board started by hand. `mount show` has none of them,
  nor its `-o`:

  ```
  samples scalars=0
  purge   true
  reload  5
  title   graph.pbtxt
  ```

  `-o <field>` prints only the values, a line per object, for a script: one
  command, not a `cut` of a column. More fields, `-o pid,log` or
  `-o pid -o log`, are on one line, apart by a tab. A field it does not know
  is an error of the command line.

  With `--color`, the labels are as they are, the values bright blue,
  `state` bold green when `up` and bold red when `dead`, `-` faint; the
  columns are as they are once the colors are cut. The values of `-o` and
  the lines of `ls` are data: never painted. The note of a dead mount on
  stderr has no color, and its `hint:` is cyan.
- What a mount is comes from `/proc`, by
  [src/lib/mounts/](../../lib/mounts/README.md): no pid file, nothing of its
  own.
- `empiric board` is TensorBoard on this machine, a process of its own,
  apart from the mounts: it outlives a mount, and one may show many
  logdirs. What a board is comes from `/proc`, as what a mount is: the
  processes of `tensorboard`, by their `--logdir`, `--port` and `--host`. No
  pid file; a TensorBoard started by hand is one too.
- A board is named as a mount is, by its target or its source, and shows
  the logdir of the graph, `<graph>.events/` next to it. So a graph names
  its board when it is not mounted too, and when it is gone. A directory
  that is no mount is an error: it has no graph. No port: a board is of a
  graph.
- `empiric board up [--listen <host:port>] [--log-file <file>]
  [--log-level <level>] [-o <field>]... [--samples plugin=n]...
  [--purge <bool>] [--reload seconds] [--title title] <target|source>` starts `tensorboard` of `PATH` in the
  background, in a session of its own, with its output appended to
  `<graph>.logs/tensorboard.log`, next to that of empiricd, by default.
  `--log-level` is as that of `mount up`: `--verbosity` of TensorBoard
  (absl.logging), `-2` to `1`, and `TF_CPP_MIN_LOG_LEVEL`, `2` to `0`, for the
  C++ of TensorFlow it loads. Its banner, `TensorBoard … at …`, is a print,
  at every level. It returns once it answers. It prints the board as
  `board show` does, `-o` too: its address alone, for a pipe, is
  `-o listen`. A graph file that is not there is an error; its
  logdir is created. A board on that logdir already is not started
  again: it is printed, and a note on stderr. It listens at
  `127.0.0.1:6006` unless `--listen`, as that of `mount up`:
  `--listen 0.0.0.0` from out of a container. If TensorBoard exits first, it
  prints what TensorBoard wrote and exits 1.
- The options of TensorBoard that `board up` passes, each with the default of
  TensorBoard, but the title. They are given rarely, so they have long names
  only, and come last in `--help`, after `-o`:

  | Option | Of TensorBoard | Default |
  |---|---|---|
  | `--samples <plugin=n>`, a,b as a and b | `--samples_per_plugin` | none: 1000 points a tag of scalars; `scalars=0` keeps all |
  | `--purge <bool>` | `--purge_orphaned_data` | `true`: a writer that starts again from an earlier step drops the points after it |
  | `--reload <seconds>` | `--reload_interval` | `5` |
  | `--title <text>` | `--window_title` | the file of the graph, `graph.pbtxt`: with boards of several graphs open, a tab tells which is which |

  The others of TensorBoard are not passed: a board of empiric is one
  logdir, that of its graph, on one address.
- `empiric board show [-o <field>] <target|source>` prints the board on
  the logdir of a graph as a status above: `listen` is where it listens, as
  told, `http://127.0.0.1:6006`; `graph` is the graph of its logdir, and
  `mount` its mount, `-` when it is not mounted. A board is always `up`: one
  that is gone is no board. None is an error,
  `<graph>: no board of tensorboard`, as of `board down`.
- `empiric board ls [-o <field>]` prints every board, a line each, as
  `mount ls`: the graph of its logdir, `-` for a logdir of no graph, of
  TensorBoard by hand, which `-o logdir` tells.
- `empiric board down <target|source>` sends SIGTERM to the boards on the
  logdir of the graph, and waits for their end.
- `empiric board inspect [-o <field>]... [--run <run>]... [--tag <tag>]...
  <target|source>` prints the tags of the events in the logdir of the graph,
  a line each, read from their files by
  [src/lib/events/](../../lib/events/README.md): no board, nor HTTP, so a
  script or an agent sees what a run wrote without a browser. A table with a
  header, each column as wide as its values:

  ```
  run      tag    kind     points  steps  from  to    last      min       max       disorder
  graph    -      graph    134     133    0     133   -         -         -         1
  minutes  price  scalars  1440    1440   0     1439  94598.95  93000.48  95106.81  0
  ```

  `points` are all the points, not the sample a board keeps (1000 of
  scalars); `steps` the steps apart, as `tensorboard --inspect` counts them:
  a board shows a point a step, so fewer steps than points are points it
  does not show. `from` and `to` are the least and the greatest step;
  `last`, `min` and `max` the values of a scalar, as short as they read
  back, `nan` too, NaN left out of `min` and `max`; `disorder` the points
  whose step goes below that of the point before, as a writer that starts
  again writes them, which a board purges. Not `tensorboard --inspect`: it
  counts by kind, not by tag, tells no value, and starts Python.
- `-o` prints the values of fields, apart by a tab, without the header;
  `--run` and `--tag` keep those runs and tags only, and none left is an
  error.
- `empiric node run <node> [--input name=value]... [--output name[=@file]]...` runs a node of
  `nodes/` on the server of the mount, as the run of ARCHITECTURE.md: it reads
  one version of `graph.pbtxt`, opens its own session at the address in
  `.empiric/server`, and prints the outputs of the node, then those of `--output`. One output
  alone is its value; more are `<name>:<n> = <value>`. A node with no outputs
  runs and prints nothing.
- A node file starts with `#!/usr/bin/env -S empiric node run`, so
  `./y.pbtxt --input x=3` is `empiric node run ./y.pbtxt --input x=3`; empiric must be
  in `PATH`.
- Names are as the inputs of a `NodeDef`: `x` is all the outputs of `x`
  (`x:0` for `--input`), `x:1` one, `^x` runs `x` and prints nothing.
- `--output x:1=@file` writes the output to a file instead of printing it, by
  its extension ([src/lib/tensor/](../../lib/tensor/README.md)): `.npy`, the
  format of NumPy, `np.load("x.npy")`; `.pb`, a `TensorProto` as
  `SerializeTensor` writes it, `tf.io.parse_tensor`, which keeps any type, a
  string too. An output of the node itself to a file is not printed either:
  one value, one place; what is left is printed as without the files. An
  output may go to several files. A file takes one output: `x` of more is an error that names `x:0`. A string has no
  `.npy`, its elements no one size.
- A value of `--input` is text of [src/lib/tensor/](../../lib/tensor/README.md),
  of the type of the output it feeds: `x=3`, `x=1,2,3`, `x='[[1 2] [3 4]]'`,
  `x=@file`, `x=@-` for stdin. In zsh, brackets need quotes. A file of `.npy`
  or `.pb` is not text: its tensor is read as it is, as `--output x=@file`
  writes it, and as `np.save`, `tf.io.serialize_tensor` and
  `tf.make_tensor_proto` write it. It must be of the type of the output fed,
  as a run does not convert it: `x takes float` names it. So a value saved
  once, as a batch of an iterator, is fed again and again, and the iterator
  does not move.
- An error of TensorFlow is its message alone, cleaned by `tf::Clean()`,
  then a line `hint:` for the errors met first: for a placeholder with no
  value, an `--input` of each placeholder the run needs and `--input` does
  not give, as `empiric node show --feeds` finds them, with its type and its shape
  when known, `hint: --input x=<float> --input k=<int32 [? 3]>`
  (TensorFlow tells only the first); and for a variable with none the node that sets
  it, an `Assign` or `AssignVariableOp` of it: `hint: v has no value yet: run
  nodes/v/assign.pbtxt first, it sets it`.
- An error of TensorFlow, such as a placeholder with no value, exits 1; a
  wrong name or value exits 2, as a wrong command line.
- `kill` stops the process, and the server stops its step: the connection
  of gRPC closes, and the server cancels the call and its step, with
  `Step ... cancelled` in the log of empiricd (`test/run-kill.test.sh`).
- The session is another matter: the server of TensorFlow keeps a session
  until its client closes it, and collects none of a client that is gone
  (`GrpcServer` makes its master with `session_gc_seconds` 0). So on
  `SIGINT`, `SIGTERM` or `SIGHUP` (Ctrl+C, `kill`, the close of a terminal)
  the run closes its session, then dies of the signal, with the exit code of
  the shell: 130, 143, 129. A second signal ends it at once, if the server
  does not answer. A thread waits for these signals, blocked in the others,
  TensorFlow's too (`test/run-signal-closes.test.sh`).
- `SIGKILL` or a crash leaves the session and its graph on the server until
  empiricd stops, as `kill -9` leaves a lock file.
- `--debug[=<mode>]` writes a summary of each tensor of the run for the tab
  Debugger V2 of TensorBoard, to the root of the logdir of the mount, where
  `empiric board up` shows it; each run is a graph of its own there, and the
  runs of all the empiricd of the graph are one run of the plugin. The modes
  are the `TensorDebugMode` of TensorFlow: `no-tensor`, `curt-health`,
  `concise-health`, `full-health` (without a value: the counts of NaN, ±Inf,
  zeros and signs, which the alerts of the plugin need) and `shape`. The
  value goes after `=`, as the node is the next argument. Debug ops are added
  to the graph of this run only, for the outputs of the nodes it runs;
  `graph.pbtxt` does not change. How, and why there is no `full-tensor`, is
  in [src/lib/tfdbg/](../../lib/tfdbg/README.md).
- `--stat[=<mode>]` prints a sum of each output in place of its value, a line
  an output, by the same probes as `--debug`
  ([src/lib/probe/](../../lib/probe/README.md)): the probe goes after the
  output in the graph of the run, and the run fetches its sum, so a tensor of
  a million values comes as a few numbers. The modes are those of `--debug`
  but `no-tensor`, which sums nothing up, and `numerics`, the default, ours:
  `type`, `shape`, `size`, then `min`, `max` and `mean` of the values but NaN,
  and the counts `nan` and `inf`:

  ```
  market/sigma:0  type double  shape [9900]  size 9900  min 0.0014  max 0.96  mean 0.17  nan 0  inf 0
  ```

  An output to a file, `-o x=@file`, is written whole, not summed. An output
  the mode does not take, a string for `numerics`, says so, `type string  no
  sum of numerics`, and its node runs all the same, as a target: an iterator
  moves as without `--stat`. The line is of `stat.h`.
- An input `x`, `x:1` or `^x` is the node `x`. In the body of a function,
  `mul:z:0` is the node `mul`, and an argument has no file: it is left out.
- The names and paths are of [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/definition/](../../lib/definition/README.md), as in empiricd.
- `main.cc` is the router: it builds the tree of commands, one call per node,
  parses the command line and turns errors into exit codes: 0 done, 1 an
  error of a command (a file that is not a node), 2 a wrong command line.
- One command per header in `commands/`: `empiric_<group>_<command>.h` with one
  function `Empiric<Group><Command>(CLI::App& group)` that adds the command and
  its callback, where the work is done, to the parent it is given, and
  returns it, so that `main.cc` adds it to the root too and sets its group;
  `empiric node show` is
  `empiric_node_show.h` with `EmpiricNodeShow()`. A group is
  `empiric_<group>.h` with `Empiric<Group>()`, which adds the group and returns
  it for its commands; `empiric.h` is `empiric` itself.
- `commands/` has the endpoints only: the options of a command and its
  callback. A small helper that only one command uses, and that does not
  touch the system (`/proc`, sockets, processes), may stay inline in the
  namespace of the command, such as `empiric::board_up::Verbosity`. What a
  second command needs, or what touches the system, goes out:
  - to [src/lib/](../../lib/README.md), as a module, when it is about the
    graph, a mount, a board, a process or the system, such as
    `lib/boards` and `lib/spawn`;
  - next to `main.cc`, in `src/cmd/empiric/`, when it is of the interface of
    `empiric` only, such as `status.h`, the format of a status and its `-o`,
    `nodes.h`, the fields of a node and their `-o`, and `stat.h`, the line of
    `node run --stat`.
    `make` builds its `.cc` into `empiric`; a command includes it as
    `"../status.h"`.
- The values of the options of a command live in `std::shared_ptr`s that its
  callback holds, so they live as long as the command. Options for every
  command, when there are some, will be a `Context` of `empiric.h`, filled by
  `Empiric()` and passed to each command.
- A command throws on an error; it prints nothing to stderr itself.
