// empiric mount up [--listen <host:port>] [--log-file <file>] [--log-level
// <level>] [--mkdir] source target: starts empiricd in the background, in a
// session of its own, with its output in a log, and returns once the graph
// is mounted. If empiricd exits first, it prints what empiricd wrote and
// exits 1. It prints the mount as empiric mount show does, --field too
// (cmd/empiric/inner/process/status.h). As docker compose up, it is up once: the same
// graph at the same target, mounted already, is left as it is, whatever the
// options, and printed as by a start, with a note on stderr.
//
// The options of empiricd are declared here again, not shared: one line each.
// tests/cli-mount-up-options.test.sh checks that every option of empiricd
// is here, with its default. --verbose of empiricd is --log-level here, by
// name, as --verbose here is of empiric itself.
//
// empiricd is the one next to empiric: make install puts them together, and
// in a build both are in build/bin/. So an empiricd of PATH never runs with
// an empiric of another version.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "cmd/empiric/handlers/mount/inner/empiricd_launcher.h"
#include "cmd/empiric/handlers/mount/inner/starter.h"
#include "cmd/empiric/handlers/mount/inner/status_reader.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/process/launcher.h"
#include "cmd/empiric/inner/process/status.h"
#include "cmd/empiric/inner/process/status_field_option.h"
#include "cmd/empiric/inner/process/status_printer.h"
#include "inner/definition/text_parser.h"
#include "inner/endpoint/endpoint.h"
#include "inner/log/logger.h"
#include "inner/mounts/mount.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::mount {

inline CLI::App*
Up(CLI::App& mount,
   const ::empiric::inner::text::ColorMode& color_mode,
   const ::empiric::inner::log::Logger& logger) {
    CLI::App* command =
        mount.add_subcommand("up", "Start empiricd in the background with a graph at a directory");
    // The values live as long as the command: its callback holds them.
    auto graph = std::make_shared<std::string>();
    auto dir = std::make_shared<std::string>();
    auto listen = std::make_shared<std::string>("127.0.0.1:1561");
    auto log = std::make_shared<std::string>();
    auto level = std::make_shared<std::string>(inner::process::Launcher::kLevel);
    auto mkdir = std::make_shared<bool>(false);
    // As those of empiricd: source and target, as in mount(8).
    command->add_option("source", *graph, "The graph to mount: a .pbtxt or .pb file")
        ->type_name("<path>")
        ->required();
    command->add_option("target", *dir, "Where to mount it")->type_name("<dir>")->required();
    // As --listen of empiricd, which checks it.
    command
        ->add_option(
            "-l,--listen",
            *listen,
            "Where to listen: <host:port>, <host> or :<port>; 0.0.0.0 for all"
        )
        ->type_name("<host:port>")
        ->capture_default_str();
    command->add_option("-f,--log-file", *log, "Where empiricd writes, appended")
        ->type_name("<file>")
        ->default_str("<graph>.logs/empiricd.log");
    // warning, not the error of empiricd: what goes wrong, as the terminal
    // tells the rest, such as where it is mounted.
    command
        ->add_option(
            "-e,--log-level",
            *level,
            "What empiricd writes: error, warning, info or debug"
        )
        ->type_name("<level>")
        // The levels are in the description: not again after <level>.
        ->check(CLI::IsMember(inner::process::Launcher::kLevels).description(""))
        ->capture_default_str();
    // As mount --mkdir of util-linux: only when asked, so that a typo in the
    // target is an error, not a new directory.
    command->add_flag("-m,--mkdir", *mkdir, "Create the target directory if it is missing");
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kMount);
    command->callback([graph, dir, listen, log, level, mkdir, fields, &color_mode, &logger] {
        const ::empiric::inner::definition::TextParser text_parser;
        const ::empiric::inner::mounts::Registry mounts;
        const ::empiric::inner::mounts::ProcessReader processes;
        const inner::client::Reader mount_reader(text_parser);
        const StatusReader reader(mount_reader, logger, mounts, processes);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const inner::process::StatusPrinter printer(colorizer);

        const inner::process::Launcher process_launcher;
        const EmpiricdLauncher launcher(process_launcher, mounts);
        const Starter starter(launcher, logger, mounts, processes);

        if (const std::optional<::empiric::inner::mounts::Mount> there =
                starter.AlreadyUp(*graph, *dir)) {
            printer.Print({reader.Read(*there)}, *fields);
            return;
        }
        // Here, as empiricd checks it, so that its error is not in the log only.
        ::empiric::inner::endpoint::Endpoint at;
        try {
            at = ::empiric::inner::endpoint::Endpoint::Parse(
                *listen,
                {.host = "127.0.0.1", .port = 1561}
            );
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--listen", error.what());
        }
        const ::empiric::inner::mounts::Mount mounted =
            starter.Start(*graph, *dir, at, {.log = *log, .level = *level}, *mkdir);
        printer.Print({reader.Read(mounted)}, *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::mount
