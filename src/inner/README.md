# src/inner/

## Purpose

The classes shared by both programs and by [src/lib/](../lib/README.md), in
packages, a directory a subject:

```
cli11/      CLI11, compiled once, and the layout of --help
definition/ the text, edits and TensorFlow check of a graph
endpoint/   an address to listen at, of --listen
events/     the events of TensorBoard in a logdir, read
layout/     the paths of the tree of a mount
log/        the messages on stderr
mounts/     the mounts of empiricd on this machine
probe/      the probes of the outputs of a run
tensor/     a tensor as text and in a file, and two compared
op/         the ops of TensorFlow
tf/         the errors of the C API of TensorFlow
version/    the versions for --version
text/       text on a terminal: colors, tables
```

New code is written as classes in an `inner/`, and the code of
[src/lib/](../lib/README.md) moves there. The rules here are for every `inner/`
of the project.

## Rules

### Where

- A class is in the `inner/` of the nearest directory that holds all its users:
  of a group of commands (`src/cmd/empiric/handlers/<group>/inner/`), of a
  program (`src/cmd/<program>/inner/`) or this one.
- Dependencies go one way: a handler, its group, its program, `src/inner/`,
  without cycles. A class may use `src/lib/` until that code moves here.

### Files and names

- One class per file: `inner::op::Registry` is `op/registry.h` and
  `op/registry.cc`. A struct of options, an enum or an error stays with its
  class. The comment at the top of the header says what the class is for.
- A package is named by a subject, `process`, and has no subpackages. Its
  namespace follows its path: `empiric::inner::op`,
  `empiric::cmd::empiric::inner::attr`.
- A header is included by its path from `src/`: `#include "inner/op/registry.h"`.
- A name is the part of the subject, then the role, with the subject left to the
  namespace: `process::StatusPrinter`. A class about the whole subject has the
  role alone: `op::Registry`. A value is named by what it is: `process::Status`.
  One role has one word, so a new one is added to this table:

| Role | What it does |
|---|---|
| registry, store | tells what there is; holds data that others read and change |
| reader, writer, parser | reads from files; writes files; reads text into values |
| printer, formatter, colorizer | prints to stdout; returns text; colors it |
| builder, maker, converter | puts a value together; makes a new one as a command line says; turns one type into another |
| editor, changer, renamer | changes a value it is given; changes one that is there; gives it another name |
| remover, extractor | removes; takes a part out |
| launcher, starter, stopper, server | starts a process; brings up what is not up; takes it down; serves until stopped |
| runner, debugger, instrumenter, watcher | runs; adds what inspects a run; adds ops to a graph; waits for something to happen |
| option | adds an option to a command |
| locator | tells where a thing is |
| comparer | compares two values |
| validator, checker | checks a value against rules |
| router, gate, binder, locker | sends messages elsewhere; blocks and lets through; binds an address; takes a lock |
| publisher, committer, opener, flusher | writes a copy for others; puts what was written in place; opens a file; writes what is buffered |

### Classes

- A package is classes only. A short helper used once is written where it is
  used, another one is a private method, `static` if it uses no field, and one
  with a subject of its own is a class. A constant is a `static constexpr` or a
  local, a type only the class needs is nested in it.
- A class is a *service*, which does something, or a *value*, which holds data
  and the methods on it.
- A service takes what it depends on in its constructor, by reference, and what
  it is given outlives it. Its methods take the data to work on. Objects are
  put together by the one who uses them: a callback of a command, or the
  `Container` of empiricd. So a class is a dependency to be given, neither a
  singleton nor a set of `static` methods.
- An interface comes with its second implementation.
