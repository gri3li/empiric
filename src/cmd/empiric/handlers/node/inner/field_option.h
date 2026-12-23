// The option -o, --field of the commands that print nodes.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

namespace empiric::cmd::empiric::handlers::node {

class FieldOption {
public:
    // The fields given, filled when the command line is parsed.
    using Selection = std::shared_ptr<std::vector<std::string>>;

    // Adds -o, --field to `command`, whose lines are `lines`: "a line per node",
    // and returns what it gets.
    Selection AddTo(CLI::App* command, const std::string& lines) const;
};

} // namespace empiric::cmd::empiric::handlers::node
