# src/inner/

## Purpose

The classes shared by both programs and by [src/lib/](../lib/README.md), in
packages, a directory a subject, one class per file:

```
op/        the ops of TensorFlow
text/      text on a terminal: colors, tables
```

An `inner/` is used only by code under the directory it is in, and a class is in
the `inner/` of the nearest directory that holds all its users: that of a group
of commands (`src/cmd/empiric/handlers/<group>/inner/`), of a program
(`src/cmd/<program>/inner/`) or this one. The packages of all of them follow the
rules here. A class here may know about the command line when all its users do.

The code of [src/lib/](../lib/README.md) moves here a class at a time; new
code starts here.

## Rules

- One class per file: `inner::op::Registry` is `op/registry.h` and
  `op/registry.cc`. A small type without logic of its own, such as a struct of
  options, an enum or an error, stays with the class it belongs to.
- The comment at the top of the header says what the class is for: there is no
  `README.md` per class.
- A package is classes only, with no free functions and no unnamed
  namespace. A short helper used once is written where it is used; another one
  is a private method, `static` if it uses no field. A constant is a
  `static constexpr` of the class or a local of the method, a type only the
  class needs is nested in it. Helpers with a subject of their own are a class:
  `op::AttrFormatter`.
- A package is named by a subject, not by a role: `process`, not `printers`.
  It has no subpackages.
- A name is the part of the subject, then the role, the subject left to the
  package or the group: `inner::process::StatusPrinter`,
  `inner::op::SignatureFormatter`. The part is left out when the class is about
  the whole subject: `inner::op::Registry`. A *registry* tells what there is, a
  *printer* prints to stdout, a *formatter* returns text, a *colorizer* colors
  it, a *reader* reads from files, a *launcher* starts a process, a *starter*
  brings something up, unless it is up already, a *stopper* takes it down and
  tells so, an *option* adds an option to a command, a *builder* puts a value
  together from others, a *writer* writes files, an *editor* changes a value it
  is given, a *maker* makes a new one of what a command line says, a *changer*
  changes one that is there, a *remover* removes it, an *extractor* takes a
  part out of a value, a *renamer* gives something another name, a *parser*
  reads a command line into values, a *runner* runs it, a *debugger* adds what
  inspects a run, a *watcher* waits for something to happen. A value is named
  by what it is: `inner::process::Status`. A *router* sends messages of one
  kind elsewhere, a *gate* blocks and lets through, a *binder* binds an
  address, a *locker* takes a lock, a *publisher* writes a copy for others to
  read, a *server* serves until it is stopped, a *committer* puts what was
  written in place, an *opener* opens a file, a *store* holds the data
  that others read and change, a *converter* turns a value of one type into
  another. A new role is added here, so that one role has one word.
- A class is a *service*, which does something and may need other services, or
  a *value*, which holds data and the methods on it.
- The constructor of a service takes what it depends on, by reference; its
  methods take the data to work on, such as a graph. A service does not create
  another one, and what it is given must outlive it.
- No class of `static` methods only, and no singleton: neither can be given as
  a dependency. A `static` method that makes an object of its class is fine.
- An interface comes with its second implementation, not before.
- The objects are put together where they are used: in the callback of a
  command, first the objects, then the work.
- Dependencies go one way: a handler, then the classes of its group, then those
  of its program, then `src/inner/`. Packages depend on each other without cycles. A class here may
  use `src/lib/` until that code moves here, and the code of `src/lib/` may use
  a class here, without cycles.
- The namespace of a package follows its path: `empiric::inner::<package>`, as
  `empiric::inner::op`, or `empiric::cmd::<program>::inner::<package>`. A name
  is unique within its package. From outside its `inner/` a class is written
  with `inner::`: `inner::op::Registry`; a package writes another one of the
  same `inner/` without it: `text::Colorizer`.
- A header is included by its path from `src/`:
  `#include "inner/op/registry.h"`,
  `#include "cmd/empiric/handlers/op/inner/list_printer.h"`.
