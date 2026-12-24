// Whether stdout and stderr take colors, by --color of empiric, decided for
// each alone: `empiric ... | less` still shows colored errors. Before Set(),
// neither: errors of the command line itself have no colors.

#pragma once

#include <string>
#include <vector>

namespace empiric::inner::text {

    class ColorMode {
      public:
        // The values of --color, in its order.
        static const std::vector<std::string> kWhens;

        // Decides once the command line is parsed, as git and ls do: "auto" colors
        // a stream that is a terminal, unless NO_COLOR is set and not empty
        // (no-color.org) or TERM is dumb; "always" colors both; "never" neither.
        // Throws std::invalid_argument for another.
        void Set(const std::string& when);

        bool Out() const { return out_; }

        bool Err() const { return err_; }

      private:
        // Whether a terminal at `fd` takes colors by itself.
        static bool Terminal(int fd);

        bool out_ = false;
        bool err_ = false;
    };

}
