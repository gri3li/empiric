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

#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/graph/checker.h"
#include "cmd/empiric/inner/graph/problem.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/node_checker.h"
#include "inner/definition/text_parser.h"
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
            const ::empiric::inner::definition::NodeChecker node_checker;
            const inner::client::Locator locator;
            const inner::client::PathFormatter paths;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::graph::Checker checker(completer, function_checker, node_checker);

            const std::filesystem::path root = locator.LocateRoot(*path);
            const std::vector<inner::graph::Problem> problems = checker.Check(
                mount_reader.ReadGraph(root)
            );
            const bool relative = std::filesystem::path(*path).is_relative();
            for (const inner::graph::Problem& problem : problems) {
                std::printf(
                    "%s: %s\n",
                    paths.Format(root / problem.File(), relative).c_str(),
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
