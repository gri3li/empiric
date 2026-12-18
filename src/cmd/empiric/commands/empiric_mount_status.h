// empiric mount status [-o field] [target|source]: the mounts of empiricd on
// this machine, or the one of a directory or a graph, in the format of
// status.h, as empiric board status: a block each, with its state,
// pid, listen, graph, logdir and log. A mount whose empiricd died shows too,
// dead, so that it is seen and stopped.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "../status.h"
#include "mounts/mounts.h"

namespace empiric {

inline void EmpiricMountStatus(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "status",
        "The mounts of empiricd on this machine, or the one of a directory or a graph: its state, "
        "pid, listen, graph, logdir and log."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command
        ->add_option(
            "graph",
            *dir,
            "the target of a mount, or its source: a graph; all of them without it"
        )
        ->type_name("<target|source>");
    const status::Selection fields = status::AddField(command);
    command->callback([dir, fields] {
        std::vector<mounts::Mount> all;
        if (dir->empty()) {
            all = mounts::List();
        } else if (const std::optional<mounts::Mount> one = mounts::Resolve(*dir)) {
            all = {*one};
        } else {
            throw std::runtime_error(mounts::Path(*dir) + ": no mount of empiricd");
        }
        std::vector<status::Status> statuses;
        for (const mounts::Mount& one : all) {
            statuses.push_back(status::Of(one));
        }
        status::Print(statuses, *fields);
    });
}

} // namespace empiric
