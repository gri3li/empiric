// What empiric fn mk --from-loop uses: a loop of control flow v1 in a scope of
// the graph, as tf.while_loop makes it, made into a While node with a function
// for its body and one for its condition (definition::Functionalize):
//
//   nodes/loop/Enter.pbtxt, Merge, Switch, ..., Exit   ->   nodes/loop.pbtxt, op: "While"
//                                                           library/Loop/nodes/...
//                                                           library/Loop_cond/nodes/...
//
// TensorFlow names what it makes for itself; here the body is the function
// asked for, the condition the one of --cond, and the functions of what is in
// the loop, an If of a tf.cond or a While of a loop in it, are named after the
// body: Loop_if_then_branch_0. The nodes of a body lose the scope, loop/mul
// becomes mul; the arguments of the body and of the condition, arg0, ...,
// take the names of the inputs of the While, the outputs of the body the same,
// and the output of the condition is cond.
// The While takes the name of the call, the scope by default. The nodes the
// loop leaves are as they were, but for the inputs that now take the While.

#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "definition/check.h"
#include "definition/edit.h"
#include "definition/loop.h"
#include "empiric_fn.h"
#include "empiric_fn_from.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {
namespace fn_loop {

// `input` of a node of the graph or of a body, ^n, n, n:1 or n:z:0, with its
// node renamed by `rename`, a node it has not left as it is.
inline std::string
Renamed(const std::string& input, const std::map<std::string, std::string>& rename) {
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

// Renames the nodes and the arguments of the body of `function` by `rename`,
// and its outputs by `outputs`: their names, the inputs that name them and
// the ret.
inline void RenameIn(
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
    *function.mutable_control_ret() = control_ret;
}

// The loop of `scope` of `def` made into a While named `call`, with the body
// `function` and the condition `cond`. Throws std::runtime_error with why it
// cannot be: no loop in the scope, more than one, a name taken.
inline fn_from::Extracted Extract(
    const tensorflow::GraphDef& def,
    const std::string& scope,
    const std::string& function,
    const std::string& cond,
    const std::string& call
) {
    const tensorflow::GraphDef made = definition::Functionalize(def, scope);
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
    if (call != loop.name() && after.contains(call)) {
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
            ours = function + (name.starts_with(kMade) ? name.substr(kMade.size()) : "_" + name);
        }
        if (!definition::IsValidFunctionName(ours)) {
            throw std::runtime_error(ours + ": not a name of a function");
        }
        const std::string other = name == cond_name ? "; --cond names another" : "";
        if (old_functions.contains(ours)) {
            throw std::runtime_error("a function " + ours + " exists" + other);
        }
        if (definition::IsOp(ours)) {
            throw std::runtime_error(ours + " is an op of TensorFlow" + other);
        }
        functions[name] = ours;
    }

    fn_from::Extracted out;
    out.def = made;
    out.def.clear_node();
    // The library: the functions of `def` as they were, then the new ones,
    // renamed, the nodes of their bodies without the scope.
    out.def.mutable_library()->clear_function();
    for (const tensorflow::FunctionDef& f : def.library().function()) {
        *out.def.mutable_library()->add_function() = f;
    }
    const std::string prefix = scope + "/";
    std::set<std::string> taken; // the nodes of the body and the condition
    for (const tensorflow::FunctionDef& f : made.library().function()) {
        const std::string& name = f.signature().name();
        if (name != body_name && name != cond_name) {
            continue;
        }
        for (const tensorflow::NodeDef& node : f.node_def()) {
            taken.insert(
                node.name().starts_with(prefix) ? node.name().substr(prefix.size()) : node.name()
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
        const std::string name = fn_from::ArgName(input, taken);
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
        definition::RenameFunction(out.def, theirs, ours);
    }

    for (const tensorflow::FunctionDef& f : out.def.library().function()) {
        const std::string& name = f.signature().name();
        if (old_functions.contains(name)) {
            continue;
        }
        out.changes.push_back("mk " + layout::FunctionPath(name) + "/" + layout::kFunctionFile);
        for (const tensorflow::NodeDef& node : f.node_def()) {
            out.changes.push_back("mk " + layout::NodePath(name, node.name()));
        }
    }
    out.changes.push_back("mk " + layout::NodePath("", call));
    for (const std::string& name : removed) {
        out.changes.push_back("rm " + layout::NodePath("", name));
    }
    for (const std::string& name : changed) {
        out.changes.push_back("ch " + layout::NodePath("", name));
    }
    return out;
}

} // namespace fn_loop
} // namespace empiric
