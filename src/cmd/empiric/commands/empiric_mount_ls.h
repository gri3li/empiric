// empiric mount ls [-o field]: the mounts of empiricd on this machine, a
// line each: its graph, which names it to empiric mount status, or the
// fields of -o of status.h, apart by a tab. A mount whose empiricd died is
// there too.
//
//   $ empiric mount ls -o graph,mount,state
//   /g/graph.pbtxt	/mnt/graph	up

#pragma once

#include <CLI/CLI.hpp>
#include <vector>

#include "../status.h"
#include "mounts/mounts.h"

namespace empiric {

inline CLI::App* EmpiricMountLs(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "ls",
        "The mounts of empiricd on this machine, a line each: its graph, or the fields of -o."
    );
    const status::Selection fields = status::AddField(command);
    command->callback([fields] {
        std::vector<status::Status> all;
        for (const mounts::Mount& one : mounts::List()) {
            all.push_back(status::Of(one));
        }
        status::List(all, *fields);
    });
    return command;
}

} // namespace empiric
