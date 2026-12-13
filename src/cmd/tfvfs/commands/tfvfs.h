// tfvfs itself: its help and version. Without a command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace tfvfs {

// The root of the tree of commands: main() adds the commands after it.
inline void Tfvfs(CLI::App& tfvfs) {
    tfvfs.set_version_flag("--version", "tfvfs 0.1.0");
    tfvfs.callback([&tfvfs] {
        if (tfvfs.get_subcommands().empty()) {
            std::cout << tfvfs.help();
        }
    });
}

} // namespace tfvfs
