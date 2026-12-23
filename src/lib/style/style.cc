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
    return inner::text::Colorizer(On(stream)).Colorize(role, text);
}

std::string Label(std::string_view text, std::size_t width) {
    return inner::text::Colorizer(false).Label(text, width);
}

} // namespace empiric::style
