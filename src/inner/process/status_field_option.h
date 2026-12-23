// The option -o, --field of the commands that print a status.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "inner/process/status.h"

namespace empiric::inner::process {

class StatusFieldOption {
public:
    // The fields given, filled when the command line is parsed.
    using Selection = std::shared_ptr<std::vector<std::string>>;

    // Adds -o, --field of the fields of `kind` to `command`, and returns what
    // it gets.
    Selection AddTo(CLI::App* command, Status::Kind kind) const;
};

} // namespace empiric::inner::process
