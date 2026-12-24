#include "inner/text/color_mode.h"

#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <unistd.h>

namespace empiric::inner::text {

    const std::vector<std::string> ColorMode::kWhens = {"auto", "always", "never"};

    void ColorMode::Set(const std::string& when) {
        if (when == "auto") {
            out_ = Terminal(STDOUT_FILENO);
            err_ = Terminal(STDERR_FILENO);
        } else if (when == "always" || when == "never") {
            out_ = err_ = when == "always";
        } else {
            throw std::invalid_argument(when + " is not auto, always or never");
        }
    }

    bool ColorMode::Terminal(int fd) {
        const char* no_color = std::getenv("NO_COLOR");
        const char* term = std::getenv("TERM");

        return isatty(fd) != 0 && (no_color == nullptr || *no_color == '\0') &&
            (term == nullptr || std::string_view(term) != "dumb");
    }

}
