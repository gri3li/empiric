// empiric check: whether TensorFlow accepts the whole graph, and all that is
// wrong with it.
//
// docs/commands/check.md

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/main/inner/graph_checker.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/text_parser.h"
#include "inner/layout/location.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"

namespace empiric::cmd::empiric::handlers::main {

    inline CLI::App* Check(CLI::App& empiric) {
        CLI::App* command = empiric.add_subcommand(
            "check",
            "Check the whole graph of a mount and print all that is wrong with it"
        );
        const auto path = std::make_shared<std::string>(".");
        command->add_option("path", *path, "A path of a mount")
            ->type_name("<path>")
            ->capture_default_str();
        command->callback([path] {
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::definition::Completer completer;
            const ::empiric::inner::definition::FunctionChecker function_checker;
            const inner::client::Locator locator;
            const inner::client::PathFormatter paths;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const GraphChecker checker(completer, function_checker);

            const std::filesystem::path root = locator.LocateRoot(*path);
            const std::vector<GraphChecker::Problem> problems = checker.Check(
                mount_reader.ReadGraph(root)
            );
            using ::empiric::inner::layout::Location;
            for (const GraphChecker::Problem& problem : problems) {
                std::filesystem::path file = root / "graph.pbtxt";
                if (!problem.node.empty()) {
                    file = root / Location::NodePath(problem.function, problem.node);
                } else if (!problem.function.empty()) {
                    file = root / Location::FunctionPath(problem.function) /
                        Location::kFunctionFile;
                }
                std::printf(
                    "%s: %s\n",
                    paths.Format(file, std::filesystem::path(*path).is_relative()).c_str(),
                    problem.message.c_str()
                );
            }
            if (!problems.empty()) {
                throw CLI::RuntimeError(1); // it has told all
            }
        });

        return command;
    }

}
