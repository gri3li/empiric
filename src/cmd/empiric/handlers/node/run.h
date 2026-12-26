// empiric node run: runs a node of a mount on its server. A run is this
// process, so ps shows it and kill stops it.
//
// docs/commands/node.md#node-run

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/feed_builder.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/handlers/node/inner/run_debugger.h"
#include "cmd/empiric/handlers/node/inner/run_hint_builder.h"
#include "cmd/empiric/handlers/node/inner/run_input_reader.h"
#include "cmd/empiric/handlers/node/inner/run_output_parser.h"
#include "cmd/empiric/handlers/node/inner/run_result_printer.h"
#include "cmd/empiric/handlers/node/inner/run_signal_watcher.h"
#include "cmd/empiric/handlers/node/inner/run_stat_builder.h"
#include "cmd/empiric/handlers/node/inner/run_stat_formatter.h"
#include "cmd/empiric/handlers/node/inner/runner.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/definition/text_parser.h"
#include "inner/log/logger.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/registry.h"
#include "inner/probe/builder.h"
#include "inner/probe/converter.h"
#include "inner/probe/mode.h"
#include "inner/tensor/formatter.h"
#include "inner/tensor/parser.h"
#include "inner/tensor/reader.h"
#include "inner/tensor/writer.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::node {

    inline CLI::App* Run(
        CLI::App& node,
        const ::empiric::inner::text::ColorMode& color_mode,
        const ::empiric::inner::log::Logger& logger
    ) {
        CLI::App* command = node.add_subcommand(
            "run",
            "Run a node on the server of its mount and print its outputs"
        );
        const auto file = std::make_shared<std::string>();
        const auto inputs = std::make_shared<std::vector<std::string>>();
        const auto outputs = std::make_shared<std::vector<std::string>>();
        const auto mode = std::make_shared<std::string>();
        command->add_option("node", *file, "A node file of nodes/ of a mount")
            ->type_name("<node>")
            ->required();
        command
            ->add_option(
                "-i,--input",
                *inputs,
                "A value for an output, such as a placeholder: x=3, x=1,2,3, x='[[1 2] [3 4]]', "
                "x=@file of text, .npy or .pb, x=@- for stdin"
            )
            ->type_name("<name>=<value>");
        command
            ->add_option(
                "-o,--output",
                *outputs,
                "More to print after the node: x for all the outputs of x, x:1 for one, ^x to run "
                "x "
                "and print nothing, x:1=@file.npy or .pb to write one to a file instead"
            )
            ->type_name("<name>");
        std::string modes;
        for (const ::empiric::inner::probe::Mode& each : ::empiric::inner::probe::Mode::kModes) {
            modes += std::string(modes.empty() ? "" : ", ") + each.name;
        }
        command
            ->add_flag(
                std::string("--debug{") + RunDebugger::kDefaultMode + "}",
                *mode,
                "Write a summary of each tensor for Debugger V2 of TensorBoard to the logdir of "
                "the "
                "mount: " +
                    modes + "; " + RunDebugger::kDefaultMode + " when no mode is given"
            )
            ->type_name("<mode>")
            ->check([](const std::string& value) {
                try {
                    ::empiric::inner::probe::Mode::ValueOf(
                        value,
                        ::empiric::inner::probe::Mode::kModes
                    );

                    return std::string();
                } catch (const std::invalid_argument& error) {
                    return std::string(error.what());
                }
            });
        std::string stats;
        for (const ::empiric::inner::probe::Mode& each : RunStatFormatter::Modes()) {
            stats += std::string(stats.empty() ? "" : ", ") + each.name;
        }
        const auto summed = std::make_shared<std::string>();
        command
            ->add_flag(
                std::string("--stat{") + RunStatFormatter::kDefault + "}",
                *summed,
                "Print a sum of each output in place of its value, made on the server: " + stats +
                    "; " + RunStatFormatter::kDefault + " when no mode is given"
            )
            ->type_name("<mode>")
            ->check([](const std::string& value) {
                try {
                    ::empiric::inner::probe::Mode::ValueOf(value, RunStatFormatter::Modes());

                    return std::string();
                } catch (const std::invalid_argument& error) {
                    return std::string(error.what());
                }
            });
        command->callback([file, inputs, outputs, mode, summed, &color_mode, &logger] {
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::tensor::Parser tensor_parser;
            const ::empiric::inner::tensor::Reader tensor_reader;
            const ::empiric::inner::tensor::Formatter tensor_formatter;
            const ::empiric::inner::tensor::Writer tensor_writer;
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const RunSignalWatcher signals;
            const RunOutputParser output_parser;
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const RunInputReader input_reader(mount_reader, tensor_reader, tensor_parser);
            const ::empiric::inner::probe::Builder probes;
            const RunInstrumenter instrumenter(probes);
            const RunGraphWriter graph_writer;
            const RunDebugger debugger(mount_reader, instrumenter, graph_writer, logger);
            const RunStatBuilder stats(probes);
            const ::empiric::inner::op::Registry registry;
            const OutputFormatter output_formatter(registry);
            const FeedBuilder feeds;
            const RunHintBuilder hints(feeds, output_formatter);
            const RunStatFormatter formatter(colorizer);
            const ::empiric::inner::probe::Converter converter;
            const RunResultPrinter printer(formatter, tensor_formatter, tensor_writer, converter);
            const inner::graph::PartExtractor parts;
            const ::empiric::inner::definition::Completer completer;
            const Runner runner(
                signals,
                output_parser,
                input_reader,
                debugger,
                stats,
                hints,
                printer,
                locator,
                mount_reader,
                parts,
                completer,
                logger
            );

            runner.Run(
                *file,
                {.inputs = *inputs, .outputs = *outputs, .debug = *mode, .stat = *summed}
            );
        });

        return command;
    }

}
