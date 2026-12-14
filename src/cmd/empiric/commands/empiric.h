// empiric itself: its help and version. Without a command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric {

// The root of the tree of commands: main() adds the commands after it.
inline void Empiric(CLI::App& empiric) {
    empiric.set_version_flag("--version", "empiric 0.1.0");
    empiric.callback([&empiric] {
        if (empiric.get_subcommands().empty()) {
            std::cout << empiric.help();
        }
    });
}

} // namespace empiric
