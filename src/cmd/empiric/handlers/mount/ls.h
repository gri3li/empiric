// empiric mount ls: the mounts on this machine.
//
// docs/commands/mount.md#mount-ls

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
#include "inner/op/library_loader.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::mount {

    inline CLI::App* Ls(
        CLI::App& mount,
        const ::empiric::inner::text::ColorMode& color_mode,
        const ::empiric::inner::log::Logger& logger
    ) {
        CLI::App* command = mount.add_subcommand(
            "ls",
            "List the mounts of empiricd on this machine, a line each"
        );
        const inner::process::StatusFieldOption field_option;
        const inner::process::StatusFieldOption::Selection fields = field_option.AddTo(
            command,
            inner::process::Status::Kind::kMount
        );
        command->callback([fields, &color_mode, &logger] {
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::mounts::ProcessReader processes;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const StatusReader reader(mount_reader, logger, mounts, processes);
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const inner::process::StatusPrinter printer(colorizer);

            printer.PrintList(reader.ReadAll(), *fields);
        });

        return command;
    }

}
