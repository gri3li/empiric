#include "inner/definition/function_editor.h"

#include <set>
#include <utility>

#include "inner/definition/area.h"
#include "inner/definition/edit_error.h"

namespace empiric::inner::definition {

    using tensorflow::AttrValue;
    using tensorflow::FunctionDef;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    void FunctionEditor::Make(GraphDef& def, const std::string& name) const {
        validator_.CheckFunctionName(name);
        if (Area::FindFunction(def, name)) {
            throw EditError(Fault::kExists, "a function " + name + " exists");
        }
        def.mutable_library()->add_function()->mutable_signature()->set_name(name);
    }

    void FunctionEditor::Put(GraphDef& def, const FunctionDef& function) const {
        const std::string& name = function.signature().name();
        if (function.node_def_size() > 0) {
            throw EditError(
                Fault::kInvalid,
                name + ": a function file has no body: its nodes are in library/" + name + "/nodes/"
            );
        }
        FunctionDef* found = Area::FindFunction(def, name);
        if (!found) {
            throw EditError(Fault::kNotFound, "no function " + name);
        }
        FunctionDef next = function;
        *next.mutable_node_def() = found->node_def();
        // Its ret names nodes of the body, or arguments.
        GraphDef copy;
        *copy.mutable_library()->add_function() = next;
        const Area area = Area::Of(copy, name);
        const std::set<std::string> names = Area::Names(*area.nodes);
        for (const std::string& node : area.Returned()) {
            if (!names.contains(node)) {
                std::string message = name;
                message += ": the ret names no node ";
                message += node;
                throw EditError(Fault::kInvalid, message);
            }
        }
        *found = std::move(next);
    }

    void FunctionEditor::Remove(GraphDef& def, const std::string& name) const {
        const FunctionDef* found = Area::FindFunction(def, name);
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

    void FunctionEditor::Rename(
        GraphDef& def,
        const std::string& from,
        const std::string& to
    ) const {
        validator_.CheckFunctionName(to);
        if (!Area::FindFunction(def, from)) {
            throw EditError(Fault::kNotFound, "no function " + from);
        }
        if (from == to) {
            return;
        }
        if (Area::FindFunction(def, to)) {
            throw EditError(Fault::kExists, "a function " + to + " exists");
        }
        Area::FindFunction(def, from)->mutable_signature()->set_name(to);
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

    std::vector<std::string> FunctionEditor::Callers(
        const GraphDef& def,
        const std::string& name
    ) const {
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

    bool FunctionEditor::Calls(const NodeDef& node, const std::string& name) {
        bool calls = node.op() == name;
        for (const auto& [key, value] : node.attr()) {
            Validator::Functions(value, [&](const std::string& function) {
                calls |= function == name;
            });
        }

        return calls;
    }

    void FunctionEditor::RenameFunctions(
        AttrValue& value,
        const std::string& from,
        const std::string& to
    ) {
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

    void FunctionEditor::RenameCalls(
        NodeDef& node,
        const std::string& from,
        const std::string& to
    ) {
        if (node.op() == from) {
            node.set_op(to);
        }
        for (auto& [key, value] : *node.mutable_attr()) {
            RenameFunctions(value, from, to);
        }
    }

}
