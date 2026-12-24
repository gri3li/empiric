// empiric itself: its help, version, -v and --color.
//
// docs/commands/README.md

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>
#include <memory>

#include "inner/log/logger.h"
#include "inner/log/tensorflow_sink.h"
#include "inner/text/color_mode.h"
#include "inner/version/formatter.h"

namespace empiric::cmd::empiric::handlers::main {

    // The root of the tree of commands: main() adds the commands after it.
    // The rest is set up once the line is parsed and must outlive the parsing.
    inline void Main(
        CLI::App& empiric,
        ::empiric::inner::text::ColorMode& color_mode,
        ::empiric::inner::log::Logger& logger,
        ::empiric::inner::log::TensorFlowSink& tensorflow_sink
    ) {
        // As empiricd: a flag says what it does, from a capital letter, no period.
        // The commands take the help flag from here.
        empiric.set_help_flag("-h,--help", "Print this help and exit");
        empiric.set_version_flag(
            "-V,--version",
            [] { return ::empiric::inner::version::Formatter().Format(); },
            "Print the versions and exit"
        );
        // -v anywhere, after a command too: a command passes on what it does not
        // know (fallthrough). The level is set once the line is parsed, before
        // the command runs and TensorFlow logs anything.
        const auto verbosity = std::make_shared<int>(0);
        empiric
            .add_flag(
                "-v,--verbose",
                *verbosity,
                "Print more: -v WARNING, -vv INFO, -vvv DEBUG" // inner::log::Logger
            )
            ->default_str(""); // a count: its default 0 says nothing
        // --color anywhere too, as -v: auto when not given, always when given
        // without a value, as git.
        const auto color = std::make_shared<std::string>("auto");
        empiric
            .add_flag(
                "--color{always}",
                *color,
                "Color the output: auto, on a terminal without NO_COLOR, always or never; always "
                "when no value is given" // inner::text::ColorMode
            )
            ->type_name("<when>")
            ->check(CLI::IsMember(::empiric::inner::text::ColorMode::kWhens).description(""));
        empiric.fallthrough();
        empiric.parse_complete_callback([verbosity, color, &color_mode, &logger, &tensorflow_sink] {
            color_mode.Set(*color);
            logger.Setup(
                "EMPIRIC",
                *verbosity,
                ::empiric::inner::log::Logger::Format::kCommandLine,
                color_mode.Err()
            );
            tensorflow_sink.Attach();
        });
        empiric.callback([&empiric] {
            if (empiric.get_subcommands().empty()) {
                std::cout << empiric.help();
            }
        });
    }

}
