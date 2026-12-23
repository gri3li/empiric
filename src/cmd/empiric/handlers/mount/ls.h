// empiric mount ls [-o field]: the mounts of empiricd on this machine, a
// line each: its graph, which names it to empiric mount show, or the fields
// of --field of cmd/empiric/inner/process/status.h, apart by a tab. A mount whose empiricd
// died is there too.
//
//   $ empiric mount ls --field graph,mount,state
//   /g/graph.pbtxt	/mnt/graph	up

#pragma once

#include <CLI/CLI.hpp>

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

inline CLI::App*
Ls(CLI::App& mount,
   const ::empiric::inner::text::ColorMode& color_mode,
   const ::empiric::inner::log::Logger& logger) {
    CLI::App* command =
        mount.add_subcommand("ls", "List the mounts of empiricd on this machine, a line each");
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kMount);
    command->callback([fields, &color_mode, &logger] {
        const ::empiric::inner::definition::TextParser text_parser;
        const ::empiric::inner::mounts::Registry mounts;
        const ::empiric::inner::mounts::ProcessReader processes;
        const inner::client::Reader mount_reader(text_parser);
        const StatusReader reader(mount_reader, logger, mounts, processes);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const inner::process::StatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::mount
