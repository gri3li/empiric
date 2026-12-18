# src/lib/cli11/

## Purpose

The implementation of [CLI11](https://github.com/CLIUtils/CLI11), compiled
once, so that a file with `#include <CLI/CLI.hpp>` builds fast; and the layout
of `--help` that empiric and empiricd share (`formatter.h`).

## Rules

- `compile_flags.txt` defines `CLI11_COMPILE`: `<CLI/CLI.hpp>` gives only the
  declarations, and `cli11.cc` has the definitions, from the `impl/*_inl.hpp`
  of `libcli11-dev`. A command that uses CLI11 gets them from `libtf.a`.
- A file with CLI11 compiles in about 2 s instead of 12; `cli11.cc` itself in
  about 8, once.
- Nothing of ours is here: a new version of CLI11 with a new `impl/` file is a
  new line in `cli11.cc`.
- CLI11 is 2.5 or newer, which `formatter.h` checks: Debian trixie has 2.4.1,
  so the `Dockerfile` takes `libcli11-dev` from forky, pinned to that one
  package. Without Docker, a system with an older CLI11 needs a newer one.
- `formatter.h` comes from tensord (`src/utils/cli11/formatter.h`), with `std`
  in place of absl. A change of the layout goes to both. Here it also does
  what CLI11 2.6 does not: the default out of the name column (2.7 has
  `enable_option_defaults()`), `Positionals:` and `Commands:` as titles,
  `COMMAND` in the usage line, as docker's, no
  spaces at the ends of lines. And one thing of its own: `-h` and `--version`
  come last in their group, after what the command does.
- The layout, as docker's: `Usage:` first, the description, then
  `Positionals:`, `Options:`, `Commands:`; short aliases of one letter, long
  names in one column after `-x, `; descriptions are not wrapped. The notes of
  an option go to the end of its description, `(repeatable; one of: ...;
  default: ...; env: ...)`, so a description does not write them. An option in
  the group `kHiddenGroup` works but is not listed.
- A description, of a command, an option or a positional, is one sentence,
  as docker's: from a capital letter, on one line, with no period at the end,
  `Print the files it would remove, remove nothing`; a command says what it
  does, `Start empiricd …`, `List the mounts …`. What does not fit a line is
  in the `README.md` of the command. `test/cli-help-descriptions.test.sh`
  checks every command, found from the help of the root.
- The commands are a block per group: `kCommon`, `Common Commands:`, first,
  then the others in the order of their first command, such as
  `kManagement`, `Management Commands:`; CLI11's default group is
  `Commands:`. CLI11 gives a new command the group of its parent, so a group
  is set on a command after its own commands are added.
- A command sets it on the root, before it adds commands, which take it from
  their parent: `app.formatter(std::make_shared<empiric::cli11::Formatter>())`.
