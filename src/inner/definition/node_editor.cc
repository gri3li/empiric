#include "inner/definition/node_editor.h"

#include <set>
#include <utility>

#include "inner/definition/area.h"
#include "inner/definition/edit_error.h"

namespace empiric::inner::definition {

    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    void NodeEditor::Put(GraphDef& def, const NodeDef& node, const std::string& function) const {
        validator_.CheckName(node.name());
        const Area area = Area::Of(def, function);
        const std::set<std::string> names = Area::Names(*area.nodes);
        for (const std::string& name : area.Referred(node)) {
            if (!names.contains(name) && name != node.name()) {
                throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
            }
        }
        validator_.CheckTemporary(area, node);
        validator_.CheckCalled(def, node);
        const int i = area.Find(node.name());
        if (i < 0) {
            *area.nodes->Add() = node;
        } else {
            *area.nodes->Mutable(i) = node;
        }
    }

    void NodeEditor::Remove(
        GraphDef& def,
        const std::string& name,
        const std::string& function
    ) const {
        const Area area = Area::Of(def, function);
        const int i = area.Find(name);
        if (i < 0) {
            throw EditError(Fault::kNotFound, "no node " + name);
        }
        for (const NodeDef& node : *area.nodes) {
            if (node.name() != name && area.Referred(node).contains(name)) {
                throw EditError(Fault::kInUse, name + " is an input of " + node.name());
            }
        }
        if (area.Returned().contains(name)) {
            throw EditError(Fault::kInUse, name + " is in the ret of the function " + function);
        }
        area.nodes->DeleteSubrange(i, 1);
    }

    void NodeEditor::Rename(
        GraphDef& def,
        const std::string& from,
        const std::string& to,
        const std::string& function
    ) const {
        validator_.CheckName(to);
        {
            const Area area = Area::Of(def, function);
            if (area.Find(from) < 0) {
                throw EditError(Fault::kNotFound, "no node " + from);
            }
            if (from == to) {
                return;
            }
            if (area.Find(to) >= 0) {
                throw EditError(Fault::kExists, "a node " + to + " exists");
            }
        }
        // On a copy: a node that leaves tmp/ may take a temporary one, and a
        // consumer out of tmp/ may come to take one.
        GraphDef next = def;
        Area area = Area::Of(next, function);
        area.Rename([&](const std::string& name) { return name == from ? to : ""; });
        for (const NodeDef& node : *area.nodes) {
            validator_.CheckTemporary(area, node, Fault::kInUse);
        }
        def = std::move(next);
    }

    void NodeEditor::RenameScope(
        GraphDef& def,
        const std::string& from,
        const std::string& to,
        const std::string& function
    ) const {
        validator_.CheckName(to);
        const std::string prefix = from + "/";
        const std::set<std::string> names = Area::Names(*Area::Of(def, function).nodes);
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
            validator_.CheckName(name);
        }
        GraphDef next = def;
        Area area = Area::Of(next, function);
        area.Rename([&](const std::string& name) {
            return name.starts_with(prefix) ? to + "/" + name.substr(prefix.size()) : "";
        });
        for (const NodeDef& node : *area.nodes) {
            validator_.CheckTemporary(area, node, Fault::kInUse);
        }
        def = std::move(next);
    }

}
