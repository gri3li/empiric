// empiric mount ls [-o field]: the mounts of empiricd on this machine, a
// line each: its graph, which names it to empiric mount show, or the fields
// of --field of components/status.h, apart by a tab. A mount whose empiricd
// died is there too.
//
//   $ empiric mount ls --field graph,mount,state
//   /g/graph.pbtxt	/mnt/graph	up

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/components/status.h"
#include "cmd/empiric/components/status_field_option.h"
#include "cmd/empiric/components/status_printer.h"
#include "cmd/empiric/mount/inner/mount_status_reader.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric {

inline CLI::App* EmpiricMountLs(CLI::App& mount) {
    CLI::App* command =
        mount.add_subcommand("ls", "List the mounts of empiricd on this machine, a line each");
    const StatusFieldOption field_option;
    const StatusFieldOption::Selection fields = field_option.AddTo(command, Status::Kind::kMount);
    command->callback([fields] {
        const MountStatusReader reader;
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const StatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric
