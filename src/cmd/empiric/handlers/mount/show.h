// empiric mount show [-o field] <target|source>: the mount of a directory
// or a graph, in the format of cmd/empiric/inner/process/status.h, as empiric board show:
// its state, pid, listen, graph, mount, logdir and log, a line each. A
// mount whose empiricd died shows too, dead, so that it is seen and
// stopped. All the mounts are of empiric mount ls.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/mount/inner/status_reader.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/process/status.h"
#include "cmd/empiric/inner/process/status_field_option.h"
#include "cmd/empiric/inner/process/status_printer.h"
#include "inner/definition/text_parser.h"
#include "inner/log/logger.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::mount {

inline CLI::App* Show(
    CLI::App& mount,
    const ::empiric::inner::text::ColorMode& color_mode,
    const ::empiric::inner::log::Logger& logger
) {
    CLI::App* command = mount.add_subcommand(
        "show",
        "Print the state, pid, listen and paths of the mount of a graph"
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("graph", *dir, "The target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kMount);
    command->callback([dir, fields, &color_mode, &logger] {
        const ::empiric::inner::definition::TextParser text_parser;
        const ::empiric::inner::mounts::Registry mounts;
        const ::empiric::inner::mounts::ProcessReader processes;
        const inner::client::Reader mount_reader(text_parser);
        const StatusReader reader(mount_reader, logger, mounts, processes);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const inner::process::StatusPrinter printer(colorizer);

        printer.Print({reader.Read(*dir)}, *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::mount
