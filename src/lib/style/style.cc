#include "style/style.h"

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

// The color of a role: its SGR parameters, as of git for the same things.
std::string_view Code(Role role) {
    switch (role) {
        case Role::kError:
            return "1;31"; // bold red
        case Role::kWarning:
            return "1;33"; // bold yellow
        case Role::kHint:
            return "33"; // yellow, as hint: of git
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

} // namespace empiric::style
