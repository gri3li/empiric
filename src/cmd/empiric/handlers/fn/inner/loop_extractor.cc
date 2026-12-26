#include "cmd/empiric/handlers/fn/inner/loop_extractor.h"

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "inner/definition/area.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/validator.h"
#include "inner/layout/location.h"
#include "inner/op/registry.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    Extraction LoopExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::string& scope,
        const std::string& function,
        const std::string& cond,
        const std::string& call
    ) const {
        const tensorflow::GraphDef part = Part(def, scope);
        const std::set<std::string> in_part = ::empiric::inner::definition::Area::Names(
            part.node()
        );
        const tensorflow::GraphDef made = functionalizer_.Functionalize(part, scope);
        std::map<std::string, std::string> before; // node -> op
        for (const tensorflow::NodeDef& node : def.node()) {
            before[node.name()] = node.op();
        }
        std::set<std::string> old_functions;
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            old_functions.insert(f.signature().name());
        }

        // The While: a node TensorFlow made, the only one in the graph; it takes
        // the name of a node of the loop, loop/LoopCond, but not its op.
        std::vector<const tensorflow::NodeDef*> loops;
        std::map<std::string, const tensorflow::NodeDef*> after;
        for (const tensorflow::NodeDef& node : made.node()) {
            after[node.name()] = &node;
            const auto old = before.find(node.name());
            if (node.op() == "While" && (old == before.end() || old->second != "While")) {
                loops.push_back(&node);
            }
        }
        if (loops.empty()) {
            throw std::runtime_error(
                "no loop in " + scope + ": no Enter of a tf.while_loop of control flow v1"
            );
        }
        if (loops.size() > 1) {
            throw std::runtime_error(
                scope + " has " + std::to_string(loops.size()) +
                " loops; take the scope of one, such as " + scope + "/" +
                loops[0]->name().substr(
                    scope.size() + 1,
                    loops[0]->name().rfind('/') - scope.size() - 1
                )
            );
        }
        const tensorflow::NodeDef& loop = *loops[0];
        if (call != loop.name() &&
            (after.contains(call) || (before.contains(call) && !in_part.contains(call)))) {
            throw std::runtime_error("a node " + call + " exists; --call names the call");
        }

        // The names of the functions TensorFlow made.
        const std::string body_name = loop.attr().at("body").func().name();
        const std::string cond_name = loop.attr().at("cond").func().name();
        std::map<std::string, std::string> functions; // TensorFlow's -> ours
        for (const tensorflow::FunctionDef& f : made.library().function()) {
            const std::string& name = f.signature().name();
            if (old_functions.contains(name)) {
                continue;
            }
            std::string ours;
            if (name == body_name) {
                ours = function;
            } else if (name == cond_name) {
                ours = cond;
            } else {
                const std::string kMade = "_functionalize";
                ours = function;
                if (name.starts_with(kMade)) {
                    ours += name.substr(kMade.size());
                } else {
                    ours += '_';
                    ours += name;
                }
            }
            if (!validator_.IsValidFunctionName(ours)) {
                throw std::runtime_error(ours + ": not a name of a function");
            }
            const std::string other = name == cond_name ? "; --cond names another" : "";
            if (old_functions.contains(ours)) {
                std::string message = "a function ";
                message += ours;
                message += " exists";
                message += other;
                throw std::runtime_error(message);
            }
            if (registry_.Has(ours)) {
                std::string message = ours;
                message += " is an op of TensorFlow" + other;
                throw std::runtime_error(message);
            }
            functions[name] = ours;
        }

        Extraction out;
        out.def = made;
        out.def.clear_node();
        // The library: the functions of `def` as they were, then the new ones,
        // renamed, the nodes of their bodies without the scope.
        out.def.mutable_library()->clear_function();
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            *out.def.mutable_library()->add_function() = f;
        }
        *out.def.mutable_library()->mutable_gradient() = def.library().gradient();
        const std::string prefix = scope + "/";
        std::set<std::string> taken; // the nodes of the body and the condition
        for (const tensorflow::FunctionDef& f : made.library().function()) {
            const std::string& name = f.signature().name();
            if (name != body_name && name != cond_name) {
                continue;
            }
            for (const tensorflow::NodeDef& node : f.node_def()) {
                taken.insert(
                    node.name().starts_with(prefix) ? node.name().substr(prefix.size())
                                                    : node.name()
                );
            }
        }
        // The arguments of the body and of the condition: of the inputs of the
        // While, in order.
        std::map<std::string, std::string> args; // arg0 -> i0
        std::map<std::string, std::string> retvals; // retval0 -> i0
        for (int i = 0; i < loop.input_size(); ++i) {
            const std::string& input = loop.input(i);
            if (input.starts_with('^')) {
                continue;
            }
            const std::string name = names_.ArgName(input, taken);
            args["arg" + std::to_string(i)] = name;
            retvals["retval" + std::to_string(i)] = name;
        }
        // The new functions in an order of their own, as the library of
        // TensorFlow has none: the body, the condition, the rest by name.
        std::map<std::string, const tensorflow::FunctionDef*> by_name;
        for (const tensorflow::FunctionDef& f : made.library().function()) {
            if (functions.contains(f.signature().name())) {
                by_name[f.signature().name()] = &f;
            }
        }
        std::vector<const tensorflow::FunctionDef*> ordered = {
            by_name.at(body_name),
            by_name.at(cond_name)
        };
        for (const auto& [name, f] : by_name) {
            if (name != body_name && name != cond_name) {
                ordered.push_back(f);
            }
        }
        for (const tensorflow::FunctionDef* each : ordered) {
            const tensorflow::FunctionDef& f = *each;
            tensorflow::FunctionDef renamed = f;
            std::map<std::string, std::string> rename;
            for (const tensorflow::NodeDef& node : f.node_def()) {
                if (node.name().starts_with(prefix)) {
                    rename[node.name()] = node.name().substr(prefix.size());
                }
            }
            const bool own = f.signature().name() == body_name || f.signature().name() == cond_name;
            if (own) {
                rename.insert(args.begin(), args.end());
            }
            // The outputs of the body are the arguments anew; the one of the
            // condition is whether to go on.
            std::map<std::string, std::string> outputs;
            if (f.signature().name() == body_name) {
                outputs = retvals;
            } else if (f.signature().name() == cond_name) {
                outputs = {{"retval0", "cond"}};
            }
            RenameIn(renamed, rename, outputs);
            *out.def.mutable_library()->add_function() = renamed;
        }

        // The graph: the nodes of `def` that stay, as they were but for an input
        // that now takes the While, which comes in the place of the first node
        // that goes.
        const std::map<std::string, std::string> to_call = {{loop.name(), call}};
        tensorflow::NodeDef caller = loop;
        caller.set_name(call);
        std::vector<std::string> removed;
        std::vector<std::string> changed;
        bool placed = false;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (!in_part.contains(node.name())) {
                *out.def.add_node() = node;
                continue;
            }
            const auto it = after.find(node.name());
            if (it == after.end() || it->second == &loop) {
                if (!placed) {
                    *out.def.add_node() = caller;
                    placed = true;
                }
                removed.push_back(node.name());
                continue;
            }
            tensorflow::NodeDef kept = node;
            kept.clear_input();
            for (const std::string& input : it->second->input()) {
                kept.add_input(Renamed(input, to_call));
            }
            if (kept.input().size() != node.input().size() ||
                !std::equal(kept.input().begin(), kept.input().end(), node.input().begin())) {
                changed.push_back(node.name());
            }
            *out.def.add_node() = kept;
        }
        // The functions TensorFlow made take our names, and what calls them, the
        // While and the nodes of the bodies, follows.
        for (const auto& [theirs, ours] : functions) {
            function_editor_.Rename(out.def, theirs, ours);
        }

        for (const tensorflow::FunctionDef& f : out.def.library().function()) {
            const std::string& name = f.signature().name();
            if (old_functions.contains(name)) {
                continue;
            }
            out.changes.push_back(
                "mk " + ::empiric::inner::layout::Location::FunctionPath(name) + "/" +
                ::empiric::inner::layout::Location::kFunctionFile
            );
            for (const tensorflow::NodeDef& node : f.node_def()) {
                out.changes.push_back(
                    "mk " + ::empiric::inner::layout::Location::NodePath(name, node.name())
                );
            }
        }
        out.changes.push_back("mk " + ::empiric::inner::layout::Location::NodePath("", call));
        for (const std::string& name : removed) {
            out.changes.push_back("rm " + ::empiric::inner::layout::Location::NodePath("", name));
        }
        for (const std::string& name : changed) {
            out.changes.push_back("ch " + ::empiric::inner::layout::Location::NodePath("", name));
        }

        return out;
    }

    tensorflow::GraphDef LoopExtractor::Part(
        const tensorflow::GraphDef& def,
        const std::string& scope
    ) const {
        const std::string prefix = scope + "/";
        const ::empiric::inner::definition::Area area{.nodes = nullptr}; // of the graph
        std::set<std::string> starts;
        for (const tensorflow::NodeDef& node : def.node()) {
            const std::set<std::string> referred = area.Referred(node);
            if (node.name().starts_with(prefix) ||
                std::any_of(referred.begin(), referred.end(), [&](const std::string& name) {
                    return name.starts_with(prefix);
                })) {
                starts.insert(node.name());
            }
        }
        tensorflow::GraphDef part = parts_.Extract(def, starts);
        completer_.Complete(part);

        return part;
    }

    std::string LoopExtractor::Renamed(
        const std::string& input,
        const std::map<std::string, std::string>& rename
    ) {
        const bool control = input.starts_with('^');
        const std::string core = control ? input.substr(1) : input;
        const size_t colon = core.find(':');
        const auto it = rename.find(core.substr(0, colon));
        if (it == rename.end()) {
            return input;
        }

        return (control ? "^" : "") + it->second +
            (colon == std::string::npos ? "" : core.substr(colon));
    }

    void LoopExtractor::RenameIn(
        tensorflow::FunctionDef& function,
        const std::map<std::string, std::string>& rename,
        const std::map<std::string, std::string>& outputs
    ) {
        tensorflow::OpDef& signature = *function.mutable_signature();
        for (auto& arg : *signature.mutable_input_arg()) {
            if (const auto it = rename.find(arg.name()); it != rename.end()) {
                arg.set_name(it->second);
            }
        }
        for (auto& arg : *signature.mutable_output_arg()) {
            if (const auto it = outputs.find(arg.name()); it != outputs.end()) {
                arg.set_name(it->second);
            }
        }
        for (tensorflow::NodeDef& node : *function.mutable_node_def()) {
            if (const auto it = rename.find(node.name()); it != rename.end()) {
                node.set_name(it->second);
            }
            for (std::string& input : *node.mutable_input()) {
                input = Renamed(input, rename);
            }
        }
        google::protobuf::Map<std::string, std::string> ret;
        for (const auto& [output, input] : function.ret()) {
            const auto it = outputs.find(output);
            ret[it == outputs.end() ? output : it->second] = Renamed(input, rename);
        }
        *function.mutable_ret() = ret;
        google::protobuf::Map<std::string, std::string> control_ret;
        for (const auto& [output, node] : function.control_ret()) {
            const auto it = rename.find(node);
            control_ret[output] = it == rename.end() ? node : it->second;
        }
        *function.mutable_control_ret() = std::move(control_ret);
    }

}
