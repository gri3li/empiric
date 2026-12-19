# src/lib/style/

## Purpose

The colors of what a command prints: a command marks a piece of text with a
role, what it is, and this module gives its color, and whether a stream takes
colors at all, by `--color`.

## Rules

- A role says what a text is, not its color: `kError`, `kWarning`, `kHint`.
  One table, `Code()`, gives the color of each, as git for the same things:
  an error bold red, a warning bold yellow, `hint:` yellow. A new color is a
  new role there, never a code in a command.
- `--color` of empiric says when, as git and ls: `auto`, the default, colors
  a stream that is a terminal, unless `NO_COLOR` is set and not empty
  (no-color.org) or `TERM` is `dumb`; `always`, as `--color` with no value,
  colors whatever the stream and `NO_COLOR`; `never` colors nothing.
- stdout and stderr are decided each: `empiric ... | less` keeps the colors
  of its errors on the terminal.
- `Setup()` decides once the command line is parsed, as `log::Setup()`.
  Before it, nothing is colored: so empiricd, which writes to a log, and an
  error of the command line itself have none.
- `Paint()` colors a text last, once it is padded or aligned: the codes have
  no width on a terminal, but have it in a string, so `%-7s` of a painted text
  is too short.
- What a command prints for a script, as the values of `-o`, is data and
  never painted.
