# src/lib/cli11/

## Purpose

The [CLI11](https://github.com/CLIUtils/CLI11) implementation, compiled once
so that a file with `#include <CLI/CLI.hpp>` builds fast, and the `--help`
layout shared by empiric and empiricd (`formatter.h`).

## Rules

- `compile_flags.txt` defines `CLI11_COMPILE`, so `<CLI/CLI.hpp>` provides only
  declarations, and `cli11.cc` provides the definitions from the
  `impl/*_inl.hpp` files of `libcli11-dev`. A command that uses CLI11 gets
  them from `libtf.a`.
- A file using CLI11 compiles in about 2 s instead of 12; `cli11.cc` itself
  takes about 8 s, once.
- Nothing of our own is here: a new CLI11 version with a new `impl/` file
  means a new line in `cli11.cc`.
- CLI11 must be 2.5 or newer, which `formatter.h` checks. Debian trixie has
  2.4.1, so the `Dockerfile` takes `libcli11-dev` from forky, pinned to that
  one package. Without Docker, a system with an older CLI11 needs a newer one.
- `formatter.h` comes from tensord (`src/utils/cli11/formatter.h`), with `std`
  instead of absl. A layout change goes to both. Here it also does what CLI11
  2.6 does not: it moves the default out of the name column (2.7 has
  `enable_option_defaults()`), uses `Positionals:` and `Commands:` as titles,
  shows `COMMAND` in the usage line as docker does, and leaves no trailing
  spaces. It also adds one rule of its own: `-h` and `--version` come last in
  their group, after the command's own options.
- The layout follows docker: `Usage:` first, then the description, then
  `Positionals:`, `Options:`, `Commands:`. Short aliases are one letter; long
  names line up in one column after `-x, `; descriptions are not wrapped. The
  notes of an option go at the end of its description,
  `(repeatable; one of: ...; default: ...; env: ...)`, so a description does
  not repeat them. An option in the `kHiddenGroup` group works but is not
  listed.
- A description of a command, an option or a positional is one sentence, as
  in docker: capitalized, on one line, with no final period, such as
  `Print the files it would remove, remove nothing`. A command description
  says what it does: `Start empiricd …`, `List the mounts …`. Anything longer
  goes in the command's `README.md`. `tests/cli-help-descriptions.test.sh`
  checks every command, found through the root's help.
- Commands are listed in one block per group: `kCommon` (`Common Commands:`)
  first, then the others in the order of their first command, such as
  `kManagement` (`Management Commands:`); CLI11's default group is
  `Commands:`. CLI11 gives a new command its parent's group, so a command's
  group is set after its subcommands are added.
- A program sets the formatter on the root before adding commands, which
  inherit it from their parent:
  `app.formatter(std::make_shared<empiric::cli11::Formatter>())`.
