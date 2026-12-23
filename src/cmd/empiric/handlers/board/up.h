// empiric board up [--listen <host:port>] [--samples plugin=n]...
// [--purge <bool>] [--reload seconds] [--title title] target|source: starts
// TensorBoard in the background on a logdir, in a session of its own, with its
// output in a log, and returns once it answers. It prints the board as
// empiric board show does, --field too (cmd/empiric/inner/process/status.h); its address
// alone, for a pipe:
// `xdg-open "$(empiric board up --field listen /mnt/g)"`.
//
// The board shows the logdir of the graph, <graph>.events next to it: a
// mount names it by its target or its source, and a graph file, mounted or
// not, by itself. A board on that logdir already is not started again: it
// is printed, and a note on stderr. --samples, --purge, --reload and --title
// go to TensorBoard as samples_per_plugin, purge_orphaned_data,
// reload_interval and window_title, with its defaults, but the title: the
// file of the graph, graph.pbtxt, so a tab tells which graph it shows.
// --listen is as that of empiric mount up (inner::endpoint::Endpoint), at
// 127.0.0.1:6006 by default; a port in use is an error with a free one in its
// hint. If TensorBoard exits first, it prints what TensorBoard wrote and exits
// 1.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/board/inner/board.h"
#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/registry.h"
#include "cmd/empiric/handlers/board/inner/starter.h"
#include "cmd/empiric/handlers/board/inner/status_reader.h"
#include "cmd/empiric/handlers/board/inner/tensorboard_launcher.h"
#include "cmd/empiric/inner/process/launcher.h"
#include "cmd/empiric/inner/process/status.h"
#include "cmd/empiric/inner/process/status_field_option.h"
#include "cmd/empiric/inner/process/status_printer.h"
#include "inner/endpoint/endpoint.h"
#include "inner/log/logger.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::board {

inline CLI::App*
Up(CLI::App& board,
   const ::empiric::inner::text::ColorMode& color_mode,
   const ::empiric::inner::log::Logger& logger) {
    CLI::App* command =
        board.add_subcommand("up", "Start TensorBoard in the background on the logdir of a graph");
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    auto listen = std::make_shared<std::string>("127.0.0.1:6006");
    auto log = std::make_shared<std::string>();
    auto level = std::make_shared<std::string>(inner::process::Launcher::kLevel);
    auto samples = std::make_shared<std::vector<std::string>>();
    auto purge = std::make_shared<bool>(true);
    auto reload = std::make_shared<double>(5);
    auto title = std::make_shared<std::string>();
    command
        ->add_option(
            "graph",
            *dir,
            "The target of a mount, or its source: a graph, whose <graph>.events it shows"
        )
        ->type_name("<target|source>")
        ->required();
    // As --listen of empiric mount up, with the port of TensorBoard.
    command
        ->add_option(
            "-l,--listen",
            *listen,
            "Where to listen: <host:port>, <host> or :<port>; 0.0.0.0 for all"
        )
        ->type_name("<host:port>")
        ->capture_default_str();
    command->add_option("-f,--log-file", *log, "Where TensorBoard writes, appended")
        ->type_name("<file>")
        ->default_str("<graph>.logs/tensorboard.log");
    // As --log-level of empiric mount up.
    command
        ->add_option(
            "-e,--log-level",
            *level,
            "What TensorBoard writes: error, warning, info or debug"
        )
        ->type_name("<level>")
        ->check(CLI::IsMember(inner::process::Launcher::kLevels).description(""))
        ->capture_default_str();
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kBoard);
    // The options of TensorBoard, rarely given: no short names. With its
    // defaults but the title.
    command
        ->add_option(
            "--samples",
            *samples,
            "How many points a tag keeps, of a plugin: scalars=0 keeps all; TensorBoard has 1000 "
            "for scalars"
        )
        ->type_name("<plugin=n>")
        // One value a --samples, so that the next argument is not one; a,b
        // as a and b.
        ->allow_extra_args(false)
        ->delimiter(',');
    command
        ->add_option(
            "--purge",
            *purge,
            "Drop the points of a writer that starts again from an earlier step: true or false"
        )
        ->type_name("<bool>")
        ->default_str("true");
    command
        ->add_option(
            "--reload",
            *reload,
            "How often TensorBoard reads the logdir again, in seconds"
        )
        ->type_name("<seconds>")
        ->check(CLI::NonNegativeNumber.description(""))
        ->capture_default_str();
    command->add_option("--title", *title, "The title of the page of TensorBoard")
        ->type_name("<text>")
        ->default_str("the file of the graph");
    command->callback(
        [dir, listen, log, level, samples, purge, reload, title, fields, &color_mode, &logger] {
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::mounts::ProcessReader processes;
            // --samples_per_plugin of TensorBoard from the values of --samples,
            // each plugin=n with n of 0 or more, 0 for all: "scalars=0,images=5".
            std::string samples_per_plugin;
            for (const std::string& sample : *samples) {
                const size_t eq = sample.find('=');
                const std::string n = eq == std::string::npos ? "" : sample.substr(eq + 1);
                if (eq == 0 || n.empty() ||
                    n.find_first_not_of("0123456789") != std::string::npos) {
                    throw CLI::ValidationError(
                        "--samples",
                        sample + ": not plugin=n, such as scalars=0"
                    );
                }
                samples_per_plugin += (samples_per_plugin.empty() ? "" : ",") + sample;
            }
            ::empiric::inner::endpoint::Endpoint at;
            try {
                at = ::empiric::inner::endpoint::Endpoint::Parse(
                    *listen,
                    {.host = "127.0.0.1", .port = Board::kPort}
                );
            } catch (const std::invalid_argument& error) {
                throw CLI::ValidationError("--listen", error.what());
            }

            const inner::process::Launcher process_launcher;
            const TensorBoardLauncher launcher(process_launcher);
            const Registry registry;
            const GraphReader graphs(mounts);
            const Starter starter(launcher, registry, graphs, logger, mounts);

            const Board shown = starter.Start(
                *dir,
                at,
                {.log = *log,
                 .level = *level,
                 .samples = samples_per_plugin,
                 .purge = *purge,
                 .reload = *reload,
                 .title = *title}
            );

            const StatusReader reader(registry, graphs, mounts, processes);
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const inner::process::StatusPrinter printer(colorizer);

            printer.Print({reader.Read(shown)}, *fields);
        }
    );
    return command;
}

} // namespace empiric::cmd::empiric::handlers::board
