// The colors of what a command prints, by what a piece of text is, not by its
// color: a command marks a piece with a role, and this module alone knows the
// color of a role and whether a stream takes colors at all.
//
//   std::fputs(style::Paint(style::Stream::kErr, style::Role::kError, "empiric error").c_str(),
//              stderr);
//
// --color of empiric says when, for stdout and stderr each: auto, the
// default, when the stream is a terminal, NO_COLOR is empty and TERM is not
// dumb, as git and ls; always; never. Before Setup(), none: so empiricd,
// which writes to a log, has no colors.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace empiric::style {

// When the streams take colors: the values of --color.
enum class When { kAuto, kAlways, kNever };

// The names of When, for --color, in its order: auto, always, never.
extern const std::vector<std::string> kWhens;

// A When by its name; throws std::invalid_argument for another.
When WhenOf(const std::string& name);

// Where a text goes.
enum class Stream { kOut, kErr };

// What a piece of text is. A label, the name of a field or a part, has no
// role: it is not painted. A value is, the same for all.
enum class Role {
    kError, // an error: empiric error: ...
    kWarning, // a warning: empiric warning: ...
    kHint, // what to do about an error: a line of hint:
    kGood, // a state that is well: up
    kBad, // a state that is not: dead, no kernel
    kTitle, // what a whole output is of: the op of op show
    kValue, // the value of a label: of a field, an attribute, a column
    kNone, // no value: -
    // Of the trees of node show only, as they were drawn before labels and
    // values: their branches and marks, the file, op and type of a node.
    kTree,
    kPath,
    kOp,
    kType,
};

// Decides for stdout and stderr each, once the command line is parsed.
void Setup(When when);

// Whether `stream` takes colors.
bool On(Stream stream);

// `text` in the color of `role` when `stream` takes colors, else as is. Paint
// a text last, once it is padded: the codes have no width on a terminal, but
// have it in a string.
std::string Paint(Stream stream, Role role, std::string_view text);

// A label before a value in a column, not painted: `text`, then spaces up to
// `width`, at least one: "state   " of a status.
std::string Label(std::string_view text, std::size_t width);

} // namespace empiric::style
