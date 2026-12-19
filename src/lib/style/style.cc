#include "style/style.h"

#include <cstddef>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unistd.h>

namespace empiric::style {
namespace {

// What Setup() sets; before it, no colors.
bool out = false;
bool err = false;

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

// Whether a terminal at `fd` takes colors by itself: NO_COLOR, of any value
// but the empty one, says no, and so does a terminal of TERM=dumb.
bool Terminal(int fd) {
    const char* no_color = std::getenv("NO_COLOR");
    const char* term = std::getenv("TERM");
    return isatty(fd) != 0 && (no_color == nullptr || *no_color == '\0') &&
        (term == nullptr || std::string_view(term) != "dumb");
}

} // namespace

const std::vector<std::string> kWhens = {"auto", "always", "never"};

When WhenOf(const std::string& name) {
    if (name == "auto") {
        return When::kAuto;
    }
    if (name == "always") {
        return When::kAlways;
    }
    if (name == "never") {
        return When::kNever;
    }
    throw std::invalid_argument(name + " is not auto, always or never");
}

void Setup(When when) {
    switch (when) {
        case When::kAuto:
            out = Terminal(STDOUT_FILENO);
            err = Terminal(STDERR_FILENO);
            return;
        case When::kAlways:
            out = err = true;
            return;
        case When::kNever:
            out = err = false;
            return;
    }
}

bool On(Stream stream) {
    return stream == Stream::kOut ? out : err;
}

std::string Paint(Stream stream, Role role, std::string_view text) {
    if (!On(stream) || text.empty()) {
        return std::string(text);
    }
    std::string painted = "\033[";
    painted += Code(role);
    painted += 'm';
    painted += text;
    painted += "\033[0m";
    return painted;
}

std::string Label(std::string_view text, std::size_t width) {
    std::string label(text);
    label.append(width > text.size() ? width - text.size() : 1, ' ');
    return label;
}

} // namespace empiric::style
