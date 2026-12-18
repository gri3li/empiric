// empiric mount status [-o field] <target|source>: the mount of a directory
// or a graph, in the format of status.h, as empiric board status: its state,
// pid, listen, graph, mount, logdir and log, a line each. A mount whose
// empiricd died shows too, dead, so that it is seen and stopped. All the
// mounts are of empiric mount ls.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#include "../status.h"
#include "mounts/mounts.h"

namespace empiric {

inline CLI::App* EmpiricMountStatus(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "status",
        "The mount of a directory or a graph: its state, pid, listen, graph, mount, logdir and log."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("graph", *dir, "the target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    const status::Selection fields = status::AddField(command);
    command->callback([dir, fields] {
        const std::optional<mounts::Mount> one = mounts::Resolve(*dir);
        if (!one) {
            throw std::runtime_error(mounts::Path(*dir) + ": no mount of empiricd");
        }
        status::Print({status::Of(*one)}, *fields);
    });
    return command;
}

} // namespace empiric
