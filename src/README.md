# src/

## Purpose

The code of empiric: two programs and the classes they are made of. This file
holds the rules for all of it; the `README.md` of a directory below adds what
is particular to it.

```
cmd/                      the programs, a directory each
  empiric/                the client of a mount
    main.cc router.h      the program: the command line and its commands
    handlers/<group>/     a command per header: node/run.h is `empiric node run`
      inner/              the classes only this group uses
    inner/<package>/      the classes several groups use
  empiricd/               the daemon that mounts a graph
    main.cc               the command line, the start and the loop of FUSE
    container.h           the objects of the process
    handlers/             a FUSE operation per header
    inner/<package>/      the classes that do the work
inner/<package>/          the classes both programs use
pch.h                     the headers make compiles once, for a quicker build
unit.h unit_main.cc       doctest, and the program of the unit tests
```

## Rules

### Layers

- A program is `main.cc`, `handlers/`, what it is called for, and `inner/`, the
  classes that do the work.
- A class is in the `inner/` of the nearest directory that holds all its users:
  of a group of commands, of a program or of `src/`.
- Dependencies go one way: a handler, its group, its program, `src/inner/`,
  without cycles.

### Files and names

- One class per file: `inner::op::Registry` is `op/registry.h` and
  `op/registry.cc`. A struct of options, an enum or an error stays with its
  class. The comment at the top of the header says what the class is for.
- A header is included by its path from `src/`: `#include "inner/op/registry.h"`.
- A package is a directory of `inner/` named by a subject, `process`, and has
  no subpackages.
- A namespace follows the path: `empiric::inner::op`,
  `empiric::cmd::empiric::inner::attr`,
  `empiric::cmd::empiricd::handlers`. The `inner` of a group of commands is
  left out: `empiric::cmd::empiric::handlers::node`. Inside `empiric::cmd`, a
  package of `src/inner/` is written in full, `::empiric::inner::text`.
- A name is the part of the subject, then the role, with the subject left to the
  namespace: `process::StatusPrinter`. A class about the whole subject has the
  role alone: `op::Registry`. A value is named by what it is: `process::Status`.
  One role has one word, so a new one is added to this table:

| Role | What it does |
|---|---|
| registry, store | tells what there is; holds data that others read and change |
| reader, writer, parser, loader, saver | reads from files; writes files; reads text into values; loads and saves a whole file |
| printer, formatter, colorizer | prints to stdout; returns text; colors it |
| builder, maker, converter, functionalizer | puts a value together; makes a new one as a command line says; turns one type into another; loops into While |
| editor, changer, renamer, completer | changes a value it is given; changes one that is there; gives it another name; fills in what it has not got |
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

## How to add

`make` finds new `.cc` files by their directory, so the `Makefile` stays as it
is. Every change in behavior comes with a test: a new file of
[tests/](../tests/README.md), a unit test, or both.

### A command of empiric

1. Write `cmd/empiric/handlers/<group>/<command>.h`: a function named as the
   command, which adds it to its parent, declares its options and, in the
   callback, puts its objects together.
2. Include it in `cmd/empiric/router.cc` and call it there.
3. Put its classes in the `inner/` that [Layers](#layers) names.
4. Describe it in `docs/commands/<group>.md`, under `## <group> <command>`,
   with every long option.

A new group also has `handlers/<group>/main.h` with `Main()`, and its file in
`docs/commands/`, linked from the `README.md` there.

### A FUSE operation of empiricd

1. Write `cmd/empiricd/handlers/<operation>.h`: a function that takes what it
   needs from the `Container` and returns 0 or `-errno`.
2. Set it in the table of `handlers/main.h`.
3. Give a new class to `container.h`, after what it depends on.
4. Describe what a user sees in [docs/concepts.md](../docs/concepts.md), and a
   new error in [docs/commands/empiricd.md](../docs/commands/empiricd.md).

### A unit test

A class with logic of its own, such as a parser, has its test beside it:
`inner/layout/location_test.cc` tests `location.h`. `make unit` finds each
`*_test.cc`, builds them into one program and runs it, in seconds.

- Include `unit.h` and use [doctest](https://github.com/doctest/doctest) by its
  long names, `DOCTEST_TEST_CASE("Location::Parse: ...")` and `DOCTEST_CHECK`. The
  name starts with the class: `build/unit --test-case='Location*'` runs its tests.
- Test what the class promises in its header, by its public methods, with real
  objects of what it takes. A class that only passes calls on needs no test.
- What the files of a mount do is tested by `UnitMount` of
  [empiricd](cmd/empiricd/README.md): it calls the operations of FUSE with no
  mount.
- A command of empiric is tested by `UnitClient` of
  [empiric](cmd/empiric/README.md): it runs the whole command line on such a mount. For `node run` and
  `resources/`, `UnitMount::Server()` is a server in the same process.
- Real mounts, processes and signals are of
  [tests/](../tests/README.md). A test there goes only when a unit test fails on
  the same break: verify this once by breaking the code.
- The program runs from the root of the project, so `tests/data/` is a path.

### A package

Make `inner/<package>/` where [Layers](#layers) says, with a header per class,
and add its line to the list in the `README.md` of that directory.
