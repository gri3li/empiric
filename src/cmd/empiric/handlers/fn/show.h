// empiric fn show: functions of the graph with their arguments, what calls them
// and their bodies, all from one version of the graph.
//
// docs/commands/fn.md#fn-show

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/details_printer.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/validator.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::fn {

    inline CLI::App* Show(CLI::App& group, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = group.add_subcommand(
            "show",
            "Print a function: its signature, arguments, ret, callers and the nodes of its body"
        );
        const auto functions = std::make_shared<std::vector<std::string>>();
        const auto parts = std::make_shared<std::map<std::string, bool>>();
        for (const std::string& part : DetailsPrinter::kParts) {
            (*parts)[part] = false;
        }
        const auto fields = std::make_shared<std::vector<std::string>>();
        command->add_option("function", *functions, "A function, such as library/SquareOf")
            ->type_name("<function>")
            ->required();
        command->add_flag("--inputs", (*parts)["inputs"], "Show the arguments it takes");
        command->add_flag("--outputs", (*parts)["outputs"], "Show its outputs");
        command->add_flag("--ret", (*parts)["ret"], "Show what each output returns");
        command->add_flag("--callers", (*parts)["callers"], "Show the nodes that call it");
        command->add_flag("--body", (*parts)["body"], "Show the nodes of its body");
        command
            ->add_option(
                "-o,--field",
                *fields,
                "Print only the values of these fields, a line per function: " +
                    CLI::detail::join(DetailsPrinter::kFields, ", ") +
                    "; with --callers or --body, a line per node: " +
                    CLI::detail::join(DetailsPrinter::kNodeFields, ", ")
            )
            ->type_name("<field>")
            // One value an -o, so that the next argument is a function; all of them
            // kept, a,b as a and b.
            ->allow_extra_args(false)
            ->delimiter(',');
        command->callback([functions, parts, fields, &color_mode] {
            std::set<std::string> chosen;
            for (const auto& [part, given] : *parts) {
                if (!given) {
                    continue;
                }
                const std::vector<std::string>& nodes = DetailsPrinter::kNodeParts;
                if (!fields->empty() &&
                    std::find(nodes.begin(), nodes.end(), part) == nodes.end()) {
                    throw CLI::ValidationError(
                        "--field",
                        "of a function, or with --callers or --body: not with --" + part
                    );
                }
                chosen.insert(part);
            }
            const std::vector<std::string>& known = chosen.empty() ? DetailsPrinter::kFields
                                                                   : DetailsPrinter::kNodeFields;
            for (const std::string& field : *fields) {
                if (std::find(known.begin(), known.end(), field) == known.end()) {
                    throw CLI::ValidationError(
                        "--field",
                        field + ": no such field of a " + (chosen.empty() ? "function" : "node") +
                            ": " + CLI::detail::join(known, ", ")
                    );
                }
            }
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::FunctionEditor function_editor(validator);
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(mounts, library_loader);
            const inner::client::PathFormatter paths;
            const Reader reader(paths);

            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const ::empiric::inner::op::SignatureFormatter formatter(colorizer);

            DetailsPrinter printer(
                reader,
                formatter,
                colorizer,
                locator,
                mount_reader,
                paths,
                function_editor,
                {.parts = chosen, .fields = *fields}
            );

            for (const std::string& function : *functions) {
                printer.Print(function);
            }
        });

        return command;
    }

}
