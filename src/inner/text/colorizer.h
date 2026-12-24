// The colors of what a command prints, by what a piece of text is, not by its
// color: a command marks a piece with a role, and the colorizer alone knows the
// color of a role. A colorizer is of one stream: it is told whether that stream
// takes colors, as ColorMode decides from --color. A new color is a new role,
// red and yellow are of what is wrong only.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace empiric::inner::text {

    class Colorizer {
      public:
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

        explicit Colorizer(bool colors)
            : colors_(colors) {}

        // `text` in the color of `role` when the colorizer has colors, else as is.
        // Paint a text last, once it is padded: the codes have no width on a
        // terminal, but have it in a string.
        std::string Colorize(Role role, std::string_view text) const;

        // A label before a value in a column, not painted: `text`, then spaces up
        // to `width`, at least one: "state   " of a status.
        std::string Label(std::string_view text, std::size_t width) const;

      private:
        // The color of a role: its SGR parameters. Red and yellow are of what is
        // wrong only: an error, a warning, a bad state. A value is bright blue, every
        // value alike: its label tells what it is. A state is bold, apart from it.
        static std::string_view Code(Role role);

        bool colors_;
    };

}
