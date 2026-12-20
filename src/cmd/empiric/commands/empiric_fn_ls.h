// empiric fn ls: the functions of the graph of the mount of the current
// directory, one per line, by name, as `name<TAB>signature<TAB>calls`:
//
//   SquareOf	(x: float) -> y: float	1
//
// the count of what calls it, nodes and gradients. Made for pipes, as op ls.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "client/client.h"
#include "definition/edit.h"
#include "empiric_fn.h"

namespace empiric {

inline CLI::App* EmpiricFnLs(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "ls",
        "List the functions of the graph, one per line: name<TAB>signature<TAB>calls"
    );
    command->callback([] {
        // A name is not needed: any one finds the mount of the current
        // directory.
        const client::NodeFile mount = client::LocateFunction("f");
        const tensorflow::GraphDef def = client::ReadGraph(mount.root);
        std::vector<const tensorflow::FunctionDef*> functions;
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            functions.push_back(&function);
        }
        std::sort(functions.begin(), functions.end(), [](const auto* a, const auto* b) {
            return a->signature().name() < b->signature().name();
        });
        for (const tensorflow::FunctionDef* function : functions) {
            const std::string& name = function->signature().name();
            std::printf(
                "%s\t%s\t%zu\n",
                name.c_str(),
                fn::Signature(function->signature()).c_str(),
                definition::Callers(def, name).size()
            );
        }
    });
    return command;
}

} // namespace empiric
