# src/lib/style/

## Purpose

The colors of command output. A command marks a piece of text with a role
(what the text is), and this module gives the color for that role and decides,
based on `--color`, whether a stream gets colors at all.

## Rules

- A role says what a text is, not what color it has. A single table, `Code()`
  of `TextColorizer` in [components/](../../components/README.md), gives the color
  of each role. A class is given a `TextColorizer`; `style::Paint()` and
  `style::Label()` stay for the code that does not take one yet.

  | Role | For | Color |
  |---|---|---|
  | `kError` | a whole error | red |
  | `kWarning` | a whole warning | yellow |
  | `kHint` | a `hint:` line | cyan: unlike a warning, it says what to do |
  | `kGood` | a healthy state: `up` | bold green |
  | `kBad` | an unhealthy state: `dead`, no kernel, steps out of order | bold red |
  | `kTitle` | the subject of the whole output: the op in `op show` | bold |
  | `kValue` | the value of a label: of a field, an attribute, a column | bright blue |
  | `kNone` | no value: `-` | faint |
  | `kTree`, `kPath`, `kOp`, `kType` | only the trees of `node show`: branches and marks, files, ops, types | faint, blue, magenta, cyan |

  A label (the name of a field, an attribute, a column or a section) has no
  role and is not colored. Every value is bright blue, the same for all: its
  label says what it is. Red and yellow are only for what is wrong: an error,
  a warning, a bad state. A state is bold, to set it apart from a value.
  Bright blue rather than blue, because blue is too dark on a dark terminal. A
  whole message is colored, so it is not bold. A new color means a new role in
  this table, never a color code inside a command.
- empiric's `--color` says when to color, as in git and ls: `auto`, the
  default, colors a stream that is a terminal, unless `NO_COLOR` is set and
  not empty (no-color.org) or `TERM` is `dumb`; `always`, the same as
  `--color` with no value, colors regardless of the stream and `NO_COLOR`;
  `never` colors nothing.
- stdout and stderr are decided separately: `empiric ... | less` still shows
  colored errors on the terminal.
- `Setup()` decides once the command line is parsed, like `log::Setup()`.
  Before that nothing is colored, so empiricd, which writes to a log, and
  errors in the command line itself have no colors.
- `Paint()` colors text last, after it has been padded or aligned: escape
  codes have no width on a terminal but do take room in a string, so `%-7s` of
  colored text comes out too short. `Label()` prints an uncolored label
  before a value in a column: the label, then the spaces.
- What a command prints for scripts, such as the values of `--field`, is data and
  is never colored.
