// empiric mount down: stops the empiricd of a mount and waits for its end, so
// that on return the graph is saved and the port free.
//
// docs/commands/mount.md#mount-down

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/mount/inner/stopper.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::mount {

    inline CLI::App* Down(CLI::App& mount, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = mount.add_subcommand(
            "down",
            "Stop the empiricd of a mount and wait for its end"
        );
        const auto dir = std::make_shared<std::string>();
        const auto lazy = std::make_shared<bool>(false);
        command->add_option("mount", *dir, "The target of the mount, or its source: the graph")
            ->type_name("<target|source>")
            ->required();
        command->add_flag(
            "--lazy",
            *lazy,
            "Stop it even if busy: its users keep a directory of no mount"
        );
        command->callback([dir, lazy, &color_mode] {
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::mounts::ProcessReader processes;
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const Stopper stopper(colorizer, mounts, processes);

            stopper.Stop(*dir, *lazy);
        });

        return command;
    }

}
