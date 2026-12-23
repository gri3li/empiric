# src/components/

## Purpose

The classes shared by the groups of commands and by the programs, one class per
file. A class that one group of commands alone needs stays in the `inner/` of
that group (see [src/cmd/empiric/](../cmd/empiric/README.md)), under the same
rules. Once a second group or program needs it, it comes here. A class here may
know about the command line when all its users do, as
`ProcessStatusFieldOption` does.

The code of [src/lib/](../lib/README.md) moves here a class at a time; new
code starts here.

## Rules

- One class per file: `OpRegistry` is `op_registry.h` and `op_registry.cc`,
  directly in the directory. A small type without logic of its own, such as a
  struct of options, an enum or an error, stays with the class it belongs to.
- The comment at the top of the header says what the class is for: there is no
  `README.md` per class.
- A component is classes only, with no free functions and no unnamed
  namespace. A short helper used once is written where it is used; another one
  is a private method, `static` if it uses no field. A constant is a
  `static constexpr` of the class or a local of the method, a type only the
  class needs is nested in it. Helpers with a subject of their own are a class:
  `op::AttrFormatter`. Older classes follow as they are touched.
- A name is the subject of the class, then the part of it, then the role:
  `NodeRemover`, `ProcessStatusPrinter`, `OpSignatureFormatter`. The part is
  left out only when the class is about the whole subject: `OpRegistry`. A
  *registry* tells what there is, a *printer* prints to stdout, a *formatter*
  returns text, a *colorizer* colors it, a *reader* reads from files, a *launcher* starts a process, a *starter* brings
  something up, unless it is up already, a *stopper* takes it down and tells so, an *option* adds an option to a command, a *builder*
  puts a value together from others, a *writer* writes files, an *editor*
  changes a value it is given, a *maker* makes a new one of what a command line
  says, a *changer* changes one that is there, a *remover*
  removes it, an *extractor* takes a part out of a value, a
  *renamer* gives something another name, a *parser* reads a command line into
  values, a *runner* runs it, a *debugger* adds what inspects a run, a
  *watcher* waits for something to happen. A value
  is named by what it is: `ProcessStatus`. A new role is added here, so that one
  role has one word.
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
- Dependencies go one way: a command, then the classes of its group, then
  `src/components/`. A component may use `src/lib/` until that code moves here,
  and the code of `src/lib/` may use a component, without cycles.
- The namespace is `empiric`, and the name of a class is unique in the whole
  project, so it says what it is about: `OpRegistry`, not `Registry`.
  A group of commands with its own namespace leaves the subject to it:
  `op::ListPrinter`.
- A header is included by its path from `src/`:
  `#include "components/op_registry.h"`,
  `#include "cmd/empiric/op/inner/op_list_printer.h"`.
