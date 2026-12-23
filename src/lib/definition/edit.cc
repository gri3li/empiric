#include "definition/edit.h"

#include <cctype>
#include <functional>
#include <set>
#include <string_view>
#include <utility>

#include "definition/definition.h"
#include "inner/definition/input.h"
#include "inner/layout/location.h"
#include "tensorflow/core/framework/op.h"

namespace empiric::definition {
namespace {

using google::protobuf::RepeatedPtrField;
using tensorflow::AttrValue;
using tensorflow::FunctionDef;
using tensorflow::GraphDef;
using tensorflow::NodeDef;

constexpr std::string_view kColocation = "loc:@";

// A new name, or "" to keep it.
using Renaming = std::function<std::string(const std::string&)>;

// The nodes of a change: those of the graph, or of the body of `function`,
// with its arguments, which inputs name too.
struct Area {
    RepeatedPtrField<NodeDef>* nodes;
    FunctionDef* function = nullptr; // none for the graph
    std::set<std::string> arguments{};
};

FunctionDef* FindFunction(GraphDef& def, const std::string& name) {
    for (FunctionDef& function : *def.mutable_library()->mutable_function()) {
        if (function.signature().name() == name) {
            return &function;
        }
    }
    return nullptr;
}

Area AreaOf(GraphDef& def, const std::string& function) {
    if (function.empty()) {
        return {.nodes = def.mutable_node()};
    }
    FunctionDef* found = FindFunction(def, function);
    if (!found) {
        throw EditError(Fault::kNotFound, "no function " + function);
    }
    Area area{.nodes = found->mutable_node_def(), .function = found};
    for (const auto& arg : found->signature().input_arg()) {
        area.arguments.insert(arg.name());
    }
    return area;
}

std::set<std::string> Names(const RepeatedPtrField<NodeDef>& nodes) {
    std::set<std::string> names;
    for (const NodeDef& node : nodes) {
        names.insert(node.name());
    }
    return names;
}

int Find(const RepeatedPtrField<NodeDef>& nodes, const std::string& name) {
    for (int i = 0; i < nodes.size(); ++i) {
        if (nodes.Get(i).name() == name) {
            return i;
        }
    }
    return -1;
}

// Whether an input is an argument of the body, not a node.
bool IsArgumentOf(const Area& area, const std::string& input) {
    return area.function && inner::definition::Input::IsArgument(input) &&
        area.arguments.contains(input);
}

// The nodes a node names: its inputs and its colocations.
std::set<std::string> Referred(const Area& area, const NodeDef& node) {
    std::set<std::string> names;
    for (const std::string& input : node.input()) {
        if (!IsArgumentOf(area, input)) {
            names.insert(inner::definition::Input::Node(input));
        }
    }
    const auto it = node.attr().find("_class");
    if (it != node.attr().end()) {
        for (const std::string& value : it->second.list().s()) {
            if (value.starts_with(kColocation)) {
                names.insert(value.substr(kColocation.size()));
            }
        }
    }
    return names;
}

// The nodes the ret and control_ret of the function of a body name.
std::set<std::string> Returned(const Area& area) {
    std::set<std::string> names;
    if (!area.function) {
        return names;
    }
    for (const auto& [key, value] : area.function->ret()) {
        if (!IsArgumentOf(area, value)) {
            names.insert(inner::definition::Input::Node(value));
        }
    }
    for (const auto& [key, value] : area.function->control_ret()) {
        names.insert(value);
    }
    return names;
}

// An input with the node it names renamed: x:1, ^x, mul:z:0 keep the rest.
std::string RenamedInput(const std::string& input, const std::string& target) {
    std::string renamed = input.starts_with('^') ? "^" : "";
    renamed += target;
    const size_t colon = input.find(':');
    if (colon != std::string::npos) {
        renamed.append(input, colon);
    }
    return renamed;
}

// Gives the nodes their new names, and the names in inputs, colocations and
// the ret of the function.
void Apply(Area& area, const Renaming& rename) {
    for (NodeDef& node : *area.nodes) {
        const std::string name = rename(node.name());
        if (!name.empty()) {
            node.set_name(name);
        }
        for (std::string& input : *node.mutable_input()) {
            if (IsArgumentOf(area, input)) {
                continue;
            }
            const std::string target = rename(inner::definition::Input::Node(input));
            if (!target.empty()) {
                input = RenamedInput(input, target);
            }
        }
        const auto it = node.mutable_attr()->find("_class");
        if (it != node.mutable_attr()->end()) {
            for (std::string& value : *it->second.mutable_list()->mutable_s()) {
                if (value.starts_with(kColocation)) {
                    const std::string target = rename(value.substr(kColocation.size()));
                    if (!target.empty()) {
                        value = std::string(kColocation) + target;
                    }
                }
            }
        }
    }
    if (!area.function) {
        return;
    }
    for (auto& [key, value] : *area.function->mutable_ret()) {
        if (!IsArgumentOf(area, value)) {
            const std::string target = rename(inner::definition::Input::Node(value));
            if (!target.empty()) {
                value = RenamedInput(value, target);
            }
        }
    }
    for (auto& [key, value] : *area.function->mutable_control_ret()) {
        const std::string target = rename(value);
        if (!target.empty()) {
            value = target;
        }
    }
}

// A node out of tmp/ that names a temporary one would name no node once the
// graph is saved without them: refused, kInvalid for a node written, kInUse
// for a move, where a node out of tmp/ takes the one moved in. Of the graph
// only: a body has no tmp/.
void CheckTemporary(const Area& area, const NodeDef& node, Fault fault = Fault::kInvalid) {
    if (area.function || inner::layout::Location::IsTemporary(node.name())) {
        return;
    }
    for (const std::string& name : Referred(area, node)) {
        if (inner::layout::Location::IsTemporary(name)) {
            throw EditError(
                fault,
                node.name() + " takes " + name + ", a temporary node: a node out of " +
                    inner::layout::Location::kTemporary + "/ cannot take one"
            );
        }
    }
}

void CheckTemporaries(const Area& area, Fault fault = Fault::kInvalid) {
    for (const NodeDef& node : *area.nodes) {
        CheckTemporary(area, node, fault);
    }
}

void CheckName(const std::string& name) {
    if (!IsValidName(name)) {
        throw EditError(Fault::kInvalid, "a bad name of a node: '" + name + "'");
    }
}

void CheckFunctionName(const std::string& name) {
    if (!IsValidFunctionName(name)) {
        throw EditError(Fault::kInvalid, "a bad name of a function: '" + name + "'");
    }
}

// The names of functions in an attribute: `func`, and those of a list.
void Functions(const AttrValue& value, const std::function<void(const std::string&)>& f) {
    if (value.has_func()) {
        f(value.func().name());
    }
    for (const auto& func : value.list().func()) {
        f(func.name());
    }
}

void RenameFunctions(AttrValue& value, const std::string& from, const std::string& to) {
    if (value.has_func() && value.func().name() == from) {
        value.mutable_func()->set_name(to);
    }
    // Not mutable_list() of a value of another kind: it would make it a list.
    if (!value.has_list()) {
        return;
    }
    for (auto& func : *value.mutable_list()->mutable_func()) {
        if (func.name() == from) {
            func.set_name(to);
        }
    }
}

// Throws, for a function that an attribute of `node` names, such as the f of
// a MapDataset, if it is neither a function of the library of `def` nor an op
// of TensorFlow: TensorFlow does not check such an attribute until a run.
void CheckCalled(const GraphDef& def, const NodeDef& node) {
    for (const auto& [key, value] : node.attr()) {
        Functions(value, [&](const std::string& function) {
            for (const FunctionDef& f : def.library().function()) {
                if (f.signature().name() == function) {
                    return;
                }
            }
            const tensorflow::OpRegistrationData* op = nullptr;
            if (tensorflow::OpRegistry::Global()->LookUp(function, &op).ok()) {
                return;
            }
            std::string message = node.name();
            message.append(": ").append(key).append(": no function ").append(function);
            message.append("; empiric fn mk makes it");
            throw EditError(Fault::kInvalid, message);
        });
    }
}

// Whether `node` calls the function `name`.
bool Calls(const NodeDef& node, const std::string& name) {
    bool calls = node.op() == name;
    for (const auto& [key, value] : node.attr()) {
        Functions(value, [&](const std::string& function) { calls |= function == name; });
    }
    return calls;
}

void RenameCalls(NodeDef& node, const std::string& from, const std::string& to) {
    if (node.op() == from) {
        node.set_op(to);
    }
    for (auto& [key, value] : *node.mutable_attr()) {
        RenameFunctions(value, from, to);
    }
}

} // namespace

void Put(GraphDef& def, const NodeDef& node, const std::string& function) {
    CheckName(node.name());
    Area area = AreaOf(def, function);
    const std::set<std::string> names = Names(*area.nodes);
    for (const std::string& name : Referred(area, node)) {
        if (!names.contains(name) && name != node.name()) {
            throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
        }
    }
    CheckTemporary(area, node);
    CheckCalled(def, node);
    const int i = Find(*area.nodes, node.name());
    if (i < 0) {
        *area.nodes->Add() = node;
    } else {
        *area.nodes->Mutable(i) = node;
    }
}

void Remove(GraphDef& def, const std::string& name, const std::string& function) {
    Area area = AreaOf(def, function);
    const int i = Find(*area.nodes, name);
    if (i < 0) {
        throw EditError(Fault::kNotFound, "no node " + name);
    }
    for (const NodeDef& node : *area.nodes) {
        if (node.name() != name && Referred(area, node).contains(name)) {
            throw EditError(Fault::kInUse, name + " is an input of " + node.name());
        }
    }
    if (Returned(area).contains(name)) {
        throw EditError(Fault::kInUse, name + " is in the ret of the function " + function);
    }
    area.nodes->DeleteSubrange(i, 1);
}

void Rename(
    GraphDef& def,
    const std::string& from,
    const std::string& to,
    const std::string& function
) {
    CheckName(to);
    {
        const Area area = AreaOf(def, function);
        if (Find(*area.nodes, from) < 0) {
            throw EditError(Fault::kNotFound, "no node " + from);
        }
        if (from == to) {
            return;
        }
        if (Find(*area.nodes, to) >= 0) {
            throw EditError(Fault::kExists, "a node " + to + " exists");
        }
    }
    // On a copy: a node that leaves tmp/ may take a temporary one, and a
    // consumer out of tmp/ may come to take one.
    GraphDef next = def;
    Area area = AreaOf(next, function);
    Apply(area, [&](const std::string& name) { return name == from ? to : ""; });
    CheckTemporaries(area, Fault::kInUse);
    def = std::move(next);
}

void RenameScope(
    GraphDef& def,
    const std::string& from,
    const std::string& to,
    const std::string& function
) {
    CheckName(to);
    const std::string prefix = from + "/";
    const std::set<std::string> names = Names(*AreaOf(def, function).nodes);
    std::set<std::string> moved;
    for (const std::string& name : names) {
        if (name.starts_with(prefix)) {
            moved.insert(to + "/" + name.substr(prefix.size()));
        }
    }
    if (moved.empty()) {
        throw EditError(Fault::kNotFound, "no scope " + from);
    }
    if (from == to) {
        return;
    }
    for (const std::string& name : names) {
        if (name.starts_with(to + "/") && !name.starts_with(prefix)) {
            throw EditError(Fault::kExists, "the scope " + to + " has nodes");
        }
    }
    for (const std::string& name : moved) {
        CheckName(name);
    }
    GraphDef next = def;
    Area area = AreaOf(next, function);
    Apply(area, [&](const std::string& name) {
        return name.starts_with(prefix) ? to + "/" + name.substr(prefix.size()) : "";
    });
    CheckTemporaries(area, Fault::kInUse);
    def = std::move(next);
}

void MakeFunction(GraphDef& def, const std::string& name) {
    CheckFunctionName(name);
    if (FindFunction(def, name)) {
        throw EditError(Fault::kExists, "a function " + name + " exists");
    }
    def.mutable_library()->add_function()->mutable_signature()->set_name(name);
}

void PutFunction(GraphDef& def, const FunctionDef& function) {
    const std::string& name = function.signature().name();
    if (function.node_def_size() > 0) {
        throw EditError(
            Fault::kInvalid,
            name + ": a function file has no body: its nodes are in library/" + name + "/nodes/"
        );
    }
    FunctionDef* found = FindFunction(def, name);
    if (!found) {
        throw EditError(Fault::kNotFound, "no function " + name);
    }
    FunctionDef next = function;
    *next.mutable_node_def() = found->node_def();
    // Its ret names nodes of the body, or arguments.
    GraphDef copy;
    *copy.mutable_library()->add_function() = next;
    const Area area = AreaOf(copy, name);
    const std::set<std::string> names = Names(*area.nodes);
    for (const std::string& node : Returned(area)) {
        if (!names.contains(node)) {
            std::string message = name;
            message += ": the ret names no node ";
            message += node;
            throw EditError(Fault::kInvalid, message);
        }
    }
    *found = std::move(next);
}

void RemoveFunction(GraphDef& def, const std::string& name) {
    const FunctionDef* found = FindFunction(def, name);
    if (!found) {
        throw EditError(Fault::kNotFound, "no function " + name);
    }
    const std::vector<std::string> callers = Callers(def, name);
    if (!callers.empty()) {
        throw EditError(Fault::kInUse, name + " is called by " + callers.front());
    }
    if (found->node_def_size() > 0) {
        throw EditError(
            Fault::kNotEmpty,
            "the function " + name + " has nodes, such as " + found->node_def(0).name()
        );
    }
    auto* functions = def.mutable_library()->mutable_function();
    for (int i = 0; i < functions->size(); ++i) {
        if (functions->Get(i).signature().name() == name) {
            functions->DeleteSubrange(i, 1);
            return;
        }
    }
}

void RenameFunction(GraphDef& def, const std::string& from, const std::string& to) {
    CheckFunctionName(to);
    if (!FindFunction(def, from)) {
        throw EditError(Fault::kNotFound, "no function " + from);
    }
    if (from == to) {
        return;
    }
    if (FindFunction(def, to)) {
        throw EditError(Fault::kExists, "a function " + to + " exists");
    }
    FindFunction(def, from)->mutable_signature()->set_name(to);
    for (NodeDef& node : *def.mutable_node()) {
        RenameCalls(node, from, to);
    }
    auto* library = def.mutable_library();
    for (FunctionDef& function : *library->mutable_function()) {
        for (NodeDef& node : *function.mutable_node_def()) {
            RenameCalls(node, from, to);
        }
        for (auto& [key, value] : *function.mutable_attr()) {
            RenameFunctions(value, from, to);
        }
    }
    for (auto& gradient : *library->mutable_gradient()) {
        if (gradient.function_name() == from) {
            gradient.set_function_name(to);
        }
        if (gradient.gradient_func() == from) {
            gradient.set_gradient_func(to);
        }
    }
}

std::vector<std::string> Callers(const GraphDef& def, const std::string& name) {
    std::vector<std::string> callers;
    for (const NodeDef& node : def.node()) {
        if (Calls(node, name)) {
            callers.push_back(node.name());
        }
    }
    for (const FunctionDef& function : def.library().function()) {
        for (const NodeDef& node : function.node_def()) {
            if (Calls(node, name)) {
                callers.push_back(function.signature().name() + ":" + node.name());
            }
        }
    }
    for (const auto& gradient : def.library().gradient()) {
        if (gradient.gradient_func() == name) {
            callers.push_back("gradient of " + gradient.function_name());
        }
    }
    return callers;
}

void Check(const GraphDef& def) {
    const Area area{.nodes = nullptr}; // of the graph: no arguments
    std::set<std::string> names;
    for (const NodeDef& node : def.node()) {
        CheckName(node.name());
        if (!names.insert(node.name()).second) {
            throw EditError(Fault::kInvalid, "two nodes " + node.name());
        }
    }
    for (const NodeDef& node : def.node()) {
        for (const std::string& name : Referred(area, node)) {
            if (!names.contains(name)) {
                throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
            }
        }
        CheckTemporary(area, node);
        CheckCalled(def, node);
    }
    for (const FunctionDef& function : def.library().function()) {
        for (const NodeDef& node : function.node_def()) {
            CheckCalled(def, node);
        }
    }
}

bool IsValidName(const std::string& name) {
    if (name.empty() || (!std::isalnum(static_cast<unsigned char>(name[0])) && name[0] != '.')) {
        return false;
    }
    for (size_t i = 0; i < name.size(); ++i) {
        const char c = name[i];
        const bool ok = std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' ||
            c == '-' || c == '/' || c == '>';
        if (!ok || (c == '/' && (i + 1 == name.size() || name[i + 1] == '/'))) {
            return false;
        }
    }
    return true;
}

bool IsValidFunctionName(const std::string& name) {
    if (name.empty() || name[0] == '.' || name[0] == '-') {
        return false;
    }
    for (const char c : name) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.' && c != '-') {
            return false;
        }
    }
    return true;
}

} // namespace empiric::definition
