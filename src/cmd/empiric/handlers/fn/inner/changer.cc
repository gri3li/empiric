#include "cmd/empiric/handlers/fn/inner/changer.h"

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>

#include "inner/definition/function_editor.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    void Changer::Change(const std::string& name, const Settings& settings) const {
        const inner::client::NodeFile located = locator_.LocateFunction(name);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(located.root);
        tensorflow::FunctionDef changed = reader_.Get(def, function, name);
        tensorflow::OpDef& signature = *changed.mutable_signature();
        for (const std::string& input : settings.removed_inputs) {
            RemoveArg(*signature.mutable_input_arg(), "--rm-input", input);
        }
        for (const std::string& output : settings.removed_outputs) {
            RemoveArg(*signature.mutable_output_arg(), "--rm-output", output);
            changed.mutable_ret()->erase(output);
        }
        for (const std::string& input : settings.inputs) {
            *signature.add_input_arg() = editor_.ParseArg("--input", input);
        }
        for (const std::string& output : settings.outputs) {
            *signature.add_output_arg() = editor_.ParseArg("--output", output);
        }
        editor_.SetRet(changed, def, settings.ret);
        changed.clear_node_def();
        editor_.Check(
            def,
            function,
            [&](tensorflow::GraphDef& next) { function_editor_.Put(next, changed); },
            settings.dry_run
        );
        if (settings.dry_run) {
            std::fputs(writer_.Text(changed).c_str(), stdout);

            return;
        }
        writer_.Write(located.root, changed);
    }

    template <class Args>
    void Changer::RemoveArg(Args& args, const std::string& option, const std::string& name) {
        const auto it = std::find_if(args.begin(), args.end(), [&](const auto& arg) {
            return arg.name() == name;
        });
        if (it == args.end()) {
            throw CLI::ValidationError(option, name + ": the function has none");
        }
        args.erase(it);
    }

}
