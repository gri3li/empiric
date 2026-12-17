// empiric mount status [target|source]: the mounts of empiricd on this
// machine, or the one of a directory or a graph: where, the graph, the server, the process and its log. A
// mount whose empiricd died shows too, so that it is seen and stopped.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "mounts/mounts.h"

namespace empiric {

inline void EmpiricMountStatus(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "status",
        "The mounts of empiricd on this machine, or the one of a directory or a graph: the graph, "
        "the server, the process and its log."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command
        ->add_option(
            "mount",
            *dir,
            "the target of a mount, or its source, the graph; all of them without it"
        )
        ->type_name("<target|source>");
    command->callback([dir] {
        std::vector<mounts::Mount> all;
        if (dir->empty()) {
            all = mounts::List();
        } else if (const std::optional<mounts::Mount> one = mounts::Resolve(*dir)) {
            all = {*one};
        } else {
            throw std::runtime_error(mounts::Path(*dir) + ": no mount of empiricd");
        }
        for (size_t i = 0; i < all.size(); ++i) {
            const mounts::Mount& mount = all[i];
            const std::optional<pid_t> pid = mounts::Daemon(mount.dir);
            std::string server = "-";
            std::string logdir = "-";
            std::string process = "none: empiricd is gone, empiric mount stop unmounts it";
            std::string log = "-";
            if (pid) {
                process = std::to_string(*pid);
                log = mounts::Stderr(*pid);
                try {
                    server = client::Server(mount.dir);
                    logdir = client::Logdir(mount.dir);
                } catch (const std::runtime_error&) {
                    server = "-";
                    logdir = "-";
                }
            }
            std::printf(
                "%s%s\n  graph   %s\n  server  %s\n  logdir  %s\n  pid     %s\n  log     %s\n",
                i > 0 ? "\n" : "",
                mount.dir.c_str(),
                mount.graph.c_str(),
                server.c_str(),
                logdir.c_str(),
                process.c_str(),
                log.empty() ? "-" : log.c_str()
            );
        }
    });
}

} // namespace empiric
