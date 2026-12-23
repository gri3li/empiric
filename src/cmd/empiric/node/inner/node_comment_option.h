// The option -c, --comment of the commands that write a node file.

#pragma once

#include <CLI/CLI.hpp>
#include <string>
#include <vector>

namespace empiric {

class NodeCommentOption {
public:
    // Adds -c, --comment to `command`, of `what`: "of the node" or such, which
    // fills `lines`.
    void AddTo(CLI::App* command, std::vector<std::string>& lines, const std::string& what) const;
};

} // namespace empiric
