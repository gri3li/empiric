# src/lib/style/

## Purpose

The colors of what a command prints: a command marks a piece of text with a
role, what it is, and this module gives its color, and whether a stream takes
colors at all, by `--color`.

## Rules

- A role says what a text is, not its color. One table, `Code()`, gives the
  color of each:

  | Role | Of | Color |
  |---|---|---|
  | `kError` | an error, whole | red |
  | `kWarning` | a warning, whole | yellow |
  | `kHint` | a line of `hint:` | cyan: apart from a warning, it is what to do |
  | `kGood` | a state that is well: `up` | bold green |
  | `kBad` | a state that is not: `dead`, no kernel, a disorder of steps | bold red |
  | `kTitle` | what a whole output is of: the op of `op show` | bold |
  | `kValue` | the value of a label: of a field, an attribute, a column | bright blue |
  | `kNone` | no value: `-` | faint |
  | `kTree`, `kPath`, `kOp`, `kType` | the trees of `node show` only: branches and marks, files, ops, types | faint, blue, magenta, cyan |

  A label, the name of a field, of an attribute, of a column or of a part,
  has no role: it is not painted. A value is bright blue, every value alike:
  its label tells what it is. Red and yellow are of what is wrong only: an
  error, a warning, a bad state; a state is bold, apart from a value. Bright
  blue, not blue: blue is dark on a dark terminal. A whole message is
  colored, so not bold. A new color is a new role there, never a code in a
  command.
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
  is too short. `Label()` is a label before a value in a column, not
  painted: the label, then the spaces.
- What a command prints for a script, as the values of `-o`, is data and
  never painted.
