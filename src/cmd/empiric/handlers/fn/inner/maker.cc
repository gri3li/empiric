#include "cmd/empiric/handlers/fn/inner/maker.h"

#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <set>
#include <stdexcept>
#include <system_error>

#include "cmd/empiric/inner/graph/problem.h"
#include "inner/definition/area.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/times.h"
#include "inner/layout/location.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

    void Maker::Make(const std::string& path, const Settings& settings) const {
        namespace fs = std::filesystem;
        const inner::client::NodeFile located = locator_.LocateFunction(path);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(located.root);
        if (reader_.Find(def, function)) {
            throw std::runtime_error(path + ": the function exists; empiric fn ch changes it");
        }
        if (registry_.Has(function)) {
            throw std::runtime_error(path + ": " + function + " is an op of TensorFlow");
        }
        if (!settings.from.empty() && !settings.from_loop.empty()) {
            throw CLI::ValidationError("--from-loop", "--from or --from-loop, not both");
        }
        if (!settings.cond.empty() && settings.from_loop.empty()) {
            throw CLI::ValidationError("--cond", "only with --from-loop");
        }
        if (!settings.call.empty() && settings.from.empty() && settings.from_loop.empty()) {
            throw CLI::ValidationError("--call", "only with --from or --from-loop");
        }
        if (!settings.from.empty() || !settings.from_loop.empty()) {
            const std::string option = settings.from.empty() ? "--from-loop" : "--from";
            const std::string& given = settings.from.empty() ? settings.from_loop : settings.from;
            if (!settings.inputs.empty() || !settings.outputs.empty() || !settings.ret.empty()) {
                throw CLI::ValidationError(
                    option,
                    "the arguments, outputs and ret come of the scope: no --input, --output or "
                    "--ret"
                );
            }
            const inner::client::NodeFile scope = locator_.LocateNodes(given);
            if (scope.location.kind != ::empiric::inner::layout::Kind::kScope ||
                scope.location.name.empty() || !scope.location.function.empty() ||
                scope.root != located.root) {
                throw std::runtime_error(given + ": not a scope of nodes/ of this mount");
            }
            const std::string caller = settings.call.empty() ? scope.location.name : settings.call;
            const std::string condition = settings.cond.empty() ? function + "_cond"
                                                                : settings.cond;
            if (!settings.from_loop.empty() && condition == function) {
                throw CLI::ValidationError("--cond", "the condition and the body are one function");
            }
            const auto extract = [&](const tensorflow::GraphDef& graph) {
                Extraction extracted = settings.from.empty()
                    ? loops_.Extract(graph, scope.location.name, function, condition, caller)
                    : scopes_.Extract(graph, scope.location.name, function, caller);
                // The call: the functions made are of the part that it needs.
                std::string broken;
                for (const inner::graph::Problem& problem :
                     edits_.Check(graph, extracted.def, "", caller)) {
                    broken += (broken.empty() ? "" : "\n") + problem.Text();
                }
                if (!broken.empty()) {
                    throw std::runtime_error(broken);
                }

                return extracted;
            };
            if (settings.dry_run) {
                for (const std::string& change : extract(def).changes) {
                    std::printf("%s\n", change.c_str());
                }

                return;
            }
            // At once, in the graph file: a node at a time, each a save of the graph,
            // takes a minute for a large loop.
            sources_.Change(located.root, [&](const tensorflow::GraphDef& graph) {
                return Untimed(extract(graph).def, graph);
            });

            return;
        }
        tensorflow::FunctionDef made;
        made.mutable_signature()->set_name(function);
        for (const std::string& input : settings.inputs) {
            *made.mutable_signature()->add_input_arg() = editor_.ParseArg("--input", input);
        }
        for (const std::string& output : settings.outputs) {
            *made.mutable_signature()->add_output_arg() = editor_.ParseArg("--output", output);
        }
        editor_.SetRet(made, def, settings.ret);
        // The body is empty: an output returns an argument, or nothing yet.
        for (const auto& arg : made.signature().output_arg()) {
            if (!made.ret().contains(arg.name())) {
                throw CLI::ValidationError(
                    "--ret",
                    arg.name() + ": an output returns nothing; the body is empty, so --ret " +
                        arg.name() +
                        "=<argument>, or empiric fn ch --output once the body has nodes"
                );
            }
        }
        editor_.Check(def, function, [&](tensorflow::GraphDef& next) {
            function_editor_.Make(next, function);
            function_editor_.Put(next, made);
        });
        if (settings.dry_run) {
            std::fputs(writer_.Text(made).c_str(), stdout);

            return;
        }
        const fs::path dir = located.root /
            ::empiric::inner::layout::Location::FunctionPath(function);
        if (!fs::create_directory(dir)) {
            throw std::runtime_error(path + ": the function exists; empiric fn ch changes it");
        }
        try {
            writer_.Write(located.root, made);
        } catch (...) {
            std::error_code ignored;
            fs::remove(dir, ignored);
            throw;
        }
    }

    tensorflow::GraphDef Maker::Untimed(
        tensorflow::GraphDef def,
        const tensorflow::GraphDef& before
    ) {
        const std::set<std::string> nodes = ::empiric::inner::definition::Area::Names(
            before.node()
        );
        for (tensorflow::NodeDef& node : *def.mutable_node()) {
            if (!nodes.contains(node.name())) {
                ::empiric::inner::definition::Times::Remove(node);
            }
        }
        std::set<std::string> functions;
        for (const tensorflow::FunctionDef& function : before.library().function()) {
            functions.insert(function.signature().name());
        }
        for (tensorflow::FunctionDef& function : *def.mutable_library()->mutable_function()) {
            if (functions.contains(function.signature().name())) {
                continue;
            }
            for (tensorflow::NodeDef& node : *function.mutable_node_def()) {
                ::empiric::inner::definition::Times::Remove(node);
            }
        }

        return def;
    }

}
