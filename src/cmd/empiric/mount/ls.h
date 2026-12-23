// empiric mount ls [-o field]: the mounts of empiricd on this machine, a
// line each: its graph, which names it to empiric mount show, or the fields
// of --field of components/process_status.h, apart by a tab. A mount whose empiricd
// died is there too.
//
//   $ empiric mount ls --field graph,mount,state
//   /g/graph.pbtxt	/mnt/graph	up

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/mount/inner/status_reader.h"
#include "components/process_status.h"
#include "components/process_status_field_option.h"
#include "components/process_status_printer.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric::cmd::empiric::mount {

inline CLI::App* Ls(CLI::App& mount) {
    CLI::App* command =
        mount.add_subcommand("ls", "List the mounts of empiricd on this machine, a line each");
    const ProcessStatusFieldOption field_option;
    const ProcessStatusFieldOption::Selection fields =
        field_option.AddTo(command, ProcessStatus::Kind::kMount);
    command->callback([fields] {
        const StatusReader reader;
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const ProcessStatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::mount
