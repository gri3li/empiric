#include "inner/probe/mode.h"

#include <stdexcept>

namespace empiric::inner::probe {

    const std::vector<Mode> Mode::kModes = {
        {"no-tensor", kNoTensor},
        {"curt-health", kCurtHealth},
        {"concise-health", kConciseHealth},
        {"full-health", kFullHealth},
        {"shape", kShape},
    };

    const Mode Mode::kNumerics = {"numerics", kNumericsValue};

    int Mode::ValueOf(const std::string& name, const std::vector<Mode>& modes) {
        std::string names;
        for (const Mode& mode : modes) {
            if (name == mode.name) {
                return mode.value;
            }
            names += std::string(names.empty() ? "" : ", ") + mode.name;
        }
        throw std::invalid_argument(name + ": not a mode, such as " + names);
    }

}
