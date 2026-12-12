# src/lib/cli/

## Purpose

The command line of a command: options from flags, variables of the environment
and defaults, and the text of `--help`.

## Rules

- A command describes each option once, in a table of `Option`: the flag, the
  variable, the default, one line of help and where the value goes. `Parse()`
  and `Help()` work from that table only, so the help cannot differ from the
  code.
- The default is text, such as `"2222"`, and goes through the same parsing as a
  flag and a variable. `kRequired` in place of a default makes the option
  required.
- A flag wins over its variable, a variable over the default. An empty variable
  counts as not set.
- A value is a `std::string`, an `int` with an optional range (`min`, `max`) or
  a `bool`. A `bool` is a flag without a value (`--debug`); in a variable or a
  default it is `1`, `true`, `yes`, `0`, `false` or `no`.
- A flag is `--name <value>` or `--name=<value>`. There are no short flags but
  `-h`, no abbreviations and no positional arguments.
- `-h`, `--help` and `--version` are built in: `Parse()` prints them to stdout
  and returns false, and the command exits 0.
- `Parse()` throws `Error` with a message for the user, such as
  `unknown option --prot, see --help`; the command prints it and exits 2.
- The module knows nothing about FUSE or TensorFlow. A command turns its
  settings into their arguments itself.
