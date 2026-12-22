#include "components/text_colorizer.h"

#include <string>
#include <string_view>

namespace empiric {
namespace {

using Role = TextColorizer::Role;

// The color of a role: its SGR parameters. Red and yellow are of what is
// wrong only: an error, a warning, a bad state. A value is bright blue, every
// value alike: its label tells what it is. A state is bold, apart from it.
std::string_view Code(Role role) {
    switch (role) {
        case Role::kError:
            return "31"; // red
        case Role::kWarning:
            return "33"; // yellow
        case Role::kHint:
            return "36"; // cyan: not a warning, what to do
        case Role::kGood:
            return "1;32"; // bold green
        case Role::kBad:
            return "1;31"; // bold red
        case Role::kTitle:
            return "1"; // bold, of no color: a heading of all
        case Role::kValue:
            return "94"; // bright blue: blue is dark on a dark terminal
        case Role::kNone:
        case Role::kTree:
            return "2"; // faint
        case Role::kPath:
            return "34"; // blue
        case Role::kOp:
            return "35"; // magenta
        case Role::kType:
            return "36"; // cyan
    }
    return "0";
}

} // namespace

std::string TextColorizer::Colorize(Role role, std::string_view text) const {
    if (!colors_ || text.empty()) {
        return std::string(text);
    }
    std::string painted = "\033[";
    painted += Code(role);
    painted += 'm';
    painted += text;
    painted += "\033[0m";
    return painted;
}

std::string TextColorizer::Label(std::string_view text, std::size_t width) const {
    std::string label(text);
    label.append(width > text.size() ? width - text.size() : 1, ' ');
    return label;
}

} // namespace empiric
