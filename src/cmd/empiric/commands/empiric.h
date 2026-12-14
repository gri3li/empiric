// empiric itself: its help, version and -v. Without a command, it prints its
// help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>
#include <memory>

#include "log/log.h"

namespace empiric {

// The root of the tree of commands: main() adds the commands after it.
inline void Empiric(CLI::App& empiric) {
    // As empiricd: a flag says what it does, from a small letter, no period.
    // The commands take the help flag from here.
    empiric.set_help_flag("-h,--help", "print this help and exit");
    empiric.set_version_flag("--version", "empiric 0.1.0", "print the version and exit");
    // -v anywhere, after a command too: a command passes on what it does not
    // know (fallthrough). The level is set once the line is parsed, before
    // the command runs and TensorFlow logs anything.
    auto verbosity = std::make_shared<int>(0);
    empiric
        .add_flag(
            "-v,--verbose",
            *verbosity,
            "print more: -v what is done, -vv the warnings of TensorFlow too,\n"
            "-vvv all the logs of TensorFlow"
        )
        ->default_str(""); // a count: its default 0 says nothing
    empiric.fallthrough();
    empiric.parse_complete_callback([verbosity] { log::Setup("empiric", *verbosity); });
    empiric.callback([&empiric] {
        if (empiric.get_subcommands().empty()) {
            std::cout << empiric.help();
        }
    });
}

} // namespace empiric
