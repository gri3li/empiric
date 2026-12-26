#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"

#include <algorithm>
#include <cctype>
#include <deque>
#include <map>
#include <stdexcept>
#include <vector>

#include "inner/definition/checked.h"
#include "inner/definition/resource.h"
#include "inner/layout/location.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::fn {

    std::string ScopeExtractor::ArgName(
        const std::string& text,
        std::set<std::string>& taken
    ) const {
        std::string name;
        for (const char c : text) {
            const auto u = static_cast<unsigned char>(c);
            name += std::isalnum(u) ? static_cast<char>(std::tolower(u)) : '_';
        }
        if (name.empty() || !std::islower(static_cast<unsigned char>(name[0]))) {
            name = "a_" + name;
        }
        std::string unique = name;
        for (int i = 1; taken.contains(unique); ++i) {
            unique = name + "_" + std::to_string(i);
        }
        taken.insert(unique);

        return unique;
    }

    Extraction ScopeExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::string& scope,
        const std::string& function,
        const std::string& call
    ) const {
        const std::string prefix = scope.empty() ? "" : scope + "/";
        std::set<std::string> in_scope;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (node.name().starts_with(prefix)) {
                in_scope.insert(node.name());
            }
        }
        tensorflow::GraphDef part = parts_.Extract(def, in_scope);
        completer_.Complete(part);
        const ::empiric::inner::definition::Checked checked(part);
        std::set<std::string> members;
        std::vector<std::string> stayed;
        for (const tensorflow::NodeDef& node : def.node()) {
            const std::string& name = node.name();
            const std::string last = name.substr(name.rfind('/') + 1);
            if (!name.starts_with(prefix) || last.starts_with('.')) {
                continue;
            }
            if (StaysOut(node, checked)) {
                stayed.push_back(name);
            } else {
                members.insert(name);
            }
        }
        if (members.empty()) {
            throw std::runtime_error(
                "no node of " + scope + " to move into a function" +
                (stayed.empty() ? "" : ": a function holds none of its nodes, such as " + stayed[0])
            );
        }
        for (const tensorflow::NodeDef& node : def.node()) {
            if (node.name() == call && !members.contains(call)) {
                throw std::runtime_error("a node " + call + " exists; --call names the call");
            }
        }
        const auto strip = [&](const std::string& name) {
            return name.substr(prefix.size());
        };

        // A node out of the scope that a node of it reaches, and that reaches one
        // of it, is between them: the call would take its own output. Not past a
        // NextIteration of a loop of control flow v1: it hands its value to the
        // next iteration, so its edge to the Merge goes back, not on, and every
        // node of a body would be after itself.
        std::map<std::string, std::vector<std::string>> consumers;
        std::set<std::string> next_iterations;
        for (const tensorflow::NodeDef& node : def.node()) {
            for (const std::string& input : node.input()) {
                consumers[OutputOf(input).node].push_back(node.name());
            }
            if (node.op() == "NextIteration" || node.op() == "RefNextIteration") {
                next_iterations.insert(node.name());
            }
        }
        std::set<std::string> after;
        std::deque<std::string> queue(members.begin(), members.end());
        while (!queue.empty()) {
            const std::string name = queue.front();
            queue.pop_front();
            if (next_iterations.contains(name)) {
                continue;
            }
            for (const std::string& consumer : consumers[name]) {
                if (!members.contains(consumer) && after.insert(consumer).second) {
                    queue.push_back(consumer);
                }
            }
        }
        for (const tensorflow::NodeDef& node : def.node()) {
            if (!members.contains(node.name())) {
                continue;
            }
            for (const std::string& input : node.input()) {
                const std::string& from = OutputOf(input).node;
                if (after.contains(from)) {
                    std::string message = from;
                    message += " is between nodes of " + scope + ": it takes one and ";
                    message += node.name();
                    message += " takes it, so the call would take its own output; move it into the "
                               "scope";
                    throw std::runtime_error(message);
                }
            }
        }

        std::map<std::string, tensorflow::NodeDef> completed;
        for (const tensorflow::NodeDef& node : part.node()) {
            completed[node.name()] = node;
        }
        std::set<std::string> names;
        for (const std::string& member : members) {
            names.insert(strip(member));
        }
        // The arguments: an output of a node out of the scope, each once, in the
        // order the nodes of the scope take them.
        tensorflow::FunctionDef made;
        tensorflow::OpDef& signature = *made.mutable_signature();
        signature.set_name(function);
        std::map<std::string, std::string> arguments; // input -> argument
        std::vector<std::string> call_inputs;
        std::vector<std::string> call_controls;
        std::set<std::string> taken = names;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (!members.contains(node.name())) {
                continue;
            }
            // As completed: TensorFlow infers no attribute in a body.
            tensorflow::NodeDef body = completed.at(node.name());
            body.set_name(strip(node.name()));
            body.mutable_attr()->erase("_class");
            body.clear_input();
            for (const std::string& input : node.input()) {
                const Output from = OutputOf(input);
                if (members.contains(from.node)) {
                    body.add_input(
                        from.index < 0 ? "^" + strip(from.node)
                                       : InputOf(strip(from.node), from.index)
                    );
                    continue;
                }
                if (from.index < 0) {
                    if (std::find(call_controls.begin(), call_controls.end(), input) ==
                        call_controls.end()) {
                        call_controls.push_back(input);
                    }
                    continue;
                }
                const std::string key = InputOf(from.node, from.index);
                auto it = arguments.find(key);
                if (it == arguments.end()) {
                    const std::string arg = ArgName(key, taken);
                    const tensorflow::DataType type = checked.OutputTypes(from.node).at(
                        static_cast<size_t>(from.index)
                    );
                    auto* added = signature.add_input_arg();
                    added->set_name(arg);
                    added->set_type(
                        static_cast<tensorflow::DataType>(type > 100 ? type - 100 : type)
                    );
                    it = arguments.emplace(key, arg).first;
                    call_inputs.push_back(key);
                }
                body.add_input(it->second);
            }
            *made.add_node_def() = body;
        }

        // The outputs: an output of a node of the scope that a node out of it
        // takes, each once, in the order of the graph.
        std::map<std::string, int> outputs; // input of the graph -> index of the call
        // Apart from the arguments: an output is no input of a node of the body.
        std::set<std::string> output_names;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (members.contains(node.name())) {
                continue;
            }
            for (const std::string& input : node.input()) {
                const Output from = OutputOf(input);
                if (!members.contains(from.node)) {
                    continue;
                }
                if (from.index < 0) {
                    continue; // a control input on the call, below
                }
                const std::string key = InputOf(from.node, from.index);
                if (outputs.contains(key)) {
                    continue;
                }
                const tensorflow::DataType type = checked.OutputTypes(from.node).at(
                    static_cast<size_t>(from.index)
                );
                auto* added = signature.add_output_arg();
                added->set_name(ArgName(InputOf(strip(from.node), from.index), output_names));
                added->set_type(static_cast<tensorflow::DataType>(type > 100 ? type - 100 : type));
                outputs.emplace(key, signature.output_arg_size() - 1);
            }
        }

        // The graph: the call in the place of the first node of the scope, the
        // nodes out of it taking the call, and the function in the library.
        Extraction out;
        out.def = def;
        out.def.clear_node();
        tensorflow::NodeDef caller;
        caller.set_name(call);
        caller.set_op(function);
        for (const std::string& input : call_inputs) {
            caller.add_input(input);
        }
        for (const std::string& input : call_controls) {
            caller.add_input(input);
        }
        bool placed = false;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (members.contains(node.name())) {
                if (!placed) {
                    *out.def.add_node() = caller;
                    placed = true;
                }
                out.changes.push_back(
                    "rm " + ::empiric::inner::layout::Location::NodePath("", node.name())
                );
                continue;
            }
            tensorflow::NodeDef kept = node;
            kept.clear_input();
            bool changed = false;
            bool control = false;
            for (const std::string& input : node.input()) {
                const Output from = OutputOf(input);
                if (!members.contains(from.node)) {
                    kept.add_input(input);
                    continue;
                }
                changed = true;
                if (from.index < 0) {
                    if (!control) {
                        kept.add_input("^" + call);
                        control = true;
                    }
                    continue;
                }
                kept.add_input(InputOf(call, outputs.at(InputOf(from.node, from.index))));
            }
            // A colocation with a node that goes is dropped.
            const auto colocation = kept.mutable_attr()->find("_class");
            if (colocation != kept.mutable_attr()->end()) {
                auto* values = colocation->second.mutable_list()->mutable_s();
                const auto gone = std::remove_if(
                    values->begin(),
                    values->end(),
                    [&](const std::string& v) {
                        return v.starts_with("loc:@") && members.contains(v.substr(5));
                    }
                );
                if (gone != values->end()) {
                    values->erase(gone, values->end());
                    changed = true;
                }
                if (values->empty()) {
                    kept.mutable_attr()->erase(colocation);
                }
            }
            if (changed) {
                out.changes.push_back(
                    "ch " + ::empiric::inner::layout::Location::NodePath("", node.name())
                );
            }
            *out.def.add_node() = kept;
        }
        *out.def.mutable_library()->add_function() = made;
        // The inputs and the ret of the body in its own form, mul:z:0, now that
        // the function is there to tell the outputs of its nodes.
        tensorflow::FunctionDef& f = *out.def.mutable_library()->mutable_function(
            out.def.library().function_size() - 1
        );
        for (tensorflow::NodeDef& node : *f.mutable_node_def()) {
            for (std::string& input : *node.mutable_input()) {
                input = bodies_.Input(out.def, function, input);
            }
        }
        for (const auto& [key, index] : outputs) {
            const Output from = OutputOf(key);
            (*f.mutable_ret())[signature.output_arg(index).name()] = bodies_.Input(
                out.def,
                function,
                InputOf(strip(from.node), from.index)
            );
        }
        std::vector<std::string> made_files = {
            "mk " + ::empiric::inner::layout::Location::FunctionPath(function) + "/" +
                ::empiric::inner::layout::Location::kFunctionFile,
        };
        for (const tensorflow::NodeDef& node : f.node_def()) {
            made_files.push_back(
                "mk " + ::empiric::inner::layout::Location::NodePath(function, node.name())
            );
        }
        made_files.push_back("mk " + ::empiric::inner::layout::Location::NodePath("", call));
        out.changes.insert(out.changes.begin(), made_files.begin(), made_files.end());

        return out;
    }

    ScopeExtractor::Output ScopeExtractor::OutputOf(const std::string& input) {
        if (input.starts_with('^')) {
            return {input.substr(1), -1};
        }
        const size_t colon = input.find(':');

        return {
            input.substr(0, colon),
            colon == std::string::npos ? 0 : std::stoi(input.substr(colon + 1)),
        };
    }

    std::string ScopeExtractor::InputOf(const std::string& node, int index) {
        return index == 0 ? node : node + ":" + std::to_string(index);
    }

    bool ScopeExtractor::StaysOut(
        const tensorflow::NodeDef& node,
        const ::empiric::inner::definition::Checked& checked
    ) {
        static const std::set<std::string> kPlaceholders = {
            "Placeholder",
            "PlaceholderV2",
            "PlaceholderWithDefault",
        };
        if (kPlaceholders.contains(node.op()) ||
            ::empiric::inner::definition::Resource::Name(node)) {
            return true;
        }
        const auto ref = [](tensorflow::DataType type) {
            return type > 100;
        };
        const auto inputs = checked.InputTypes(node.name());
        const auto outputs = checked.OutputTypes(node.name());

        return std::any_of(inputs.begin(), inputs.end(), ref) ||
            std::any_of(outputs.begin(), outputs.end(), ref);
    }

}
