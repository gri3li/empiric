// empiric mount down [--lazy] target|source: stops the empiricd of a mount,
// which unmounts and exits, and waits for its end: then the graph is saved
// and its port free. A mount whose empiricd died ("Transport endpoint is not
// connected") is unmounted with fusermount3 -u.
//
// As umount(8), a busy mount is not stopped: a process has its current
// directory in it, or a file of it open. The error lists them. --lazy stops
// it all the same, as umount --lazy: the mount leaves the tree at once, and
// those processes keep what they had, a directory of no mount.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/components/mount_stopper.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric {

inline CLI::App* EmpiricMountDown(CLI::App& mount) {
    CLI::App* command =
        mount.add_subcommand("down", "Stop the empiricd of a mount and wait for its end");
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    auto lazy = std::make_shared<bool>(false);
    command->add_option("mount", *dir, "The target of the mount, or its source: the graph")
        ->type_name("<target|source>")
        ->required();
    // No -l, as of umount: -l is --listen of empiric mount up.
    command
        ->add_flag("--lazy", *lazy, "Stop it even if busy: its users keep a directory of no mount");
    command->callback([dir, lazy] {
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const MountStopper stopper(colorizer);

        stopper.Stop(*dir, *lazy);
    });
    return command;
}

} // namespace empiric
