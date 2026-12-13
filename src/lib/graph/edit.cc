#include "graph/edit.h"

#include <cctype>
#include <functional>
#include <set>

#include "graph/graph.h"

namespace tfvfs::graph {
namespace {

using tensorflow::GraphDef;
using tensorflow::NodeDef;

const char kColocation[] = "loc:@";

// A new name for a node, or "" to keep it.
using Renaming = std::function<std::string(const std::string&)>;

std::set<std::string> Names(const GraphDef& def) {
    std::set<std::string> names;
    for (const NodeDef& node : def.node()) {
        names.insert(node.name());
    }
    return names;
}

int Find(const GraphDef& def, const std::string& name) {
    for (int i = 0; i < def.node_size(); ++i) {
        if (def.node(i).name() == name) {
            return i;
        }
    }
    return -1;
}

// The nodes a node names: its inputs and its colocations.
std::set<std::string> Referred(const NodeDef& node) {
    std::set<std::string> names;
    for (const std::string& input : node.input()) {
        names.insert(InputNode(input));
    }
    const auto it = node.attr().find("_class");
    if (it != node.attr().end()) {
        for (const std::string& value : it->second.list().s()) {
            if (value.rfind(kColocation, 0) == 0) {
                names.insert(value.substr(sizeof(kColocation) - 1));
            }
        }
    }
    return names;
}

// Gives the nodes their new names, and the names in inputs and colocations.
void Apply(GraphDef& def, const Renaming& rename) {
    for (NodeDef& node : *def.mutable_node()) {
        const std::string name = rename(node.name());
        if (!name.empty()) {
            node.set_name(name);
        }
        for (std::string& input : *node.mutable_input()) {
            const bool control = !input.empty() && input[0] == '^';
            const std::string target = rename(InputNode(input));
            if (!target.empty()) {
                const size_t colon = input.find(':');
                input = (control ? "^" : "") + target +
                        (colon == std::string::npos ? "" : input.substr(colon));
            }
        }
        const auto it = node.mutable_attr()->find("_class");
        if (it != node.mutable_attr()->end()) {
            for (std::string& value : *it->second.mutable_list()->mutable_s()) {
                if (value.rfind(kColocation, 0) == 0) {
                    const std::string target = rename(value.substr(sizeof(kColocation) - 1));
                    if (!target.empty()) {
                        value = kColocation + target;
                    }
                }
            }
        }
    }
}

void CheckName(const std::string& name) {
    if (!IsValidName(name)) {
        throw EditError(Fault::kInvalid, "a bad name of a node: '" + name + "'");
    }
}

} // namespace

void Put(GraphDef& def, const NodeDef& node) {
    CheckName(node.name());
    const std::set<std::string> names = Names(def);
    for (const std::string& name : Referred(node)) {
        if (!names.count(name) && name != node.name()) {
            throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
        }
    }
    const int i = Find(def, node.name());
    if (i < 0) {
        *def.add_node() = node;
    } else {
        *def.mutable_node(i) = node;
    }
}

void Remove(GraphDef& def, const std::string& name) {
    const int i = Find(def, name);
    if (i < 0) {
        throw EditError(Fault::kNotFound, "no node " + name);
    }
    for (const NodeDef& node : def.node()) {
        if (node.name() != name && Referred(node).count(name)) {
            throw EditError(Fault::kInUse, name + " is an input of " + node.name());
        }
    }
    def.mutable_node()->DeleteSubrange(i, 1);
}

void Rename(GraphDef& def, const std::string& from, const std::string& to) {
    CheckName(to);
    if (Find(def, from) < 0) {
        throw EditError(Fault::kNotFound, "no node " + from);
    }
    if (from == to) {
        return;
    }
    if (Find(def, to) >= 0) {
        throw EditError(Fault::kExists, "a node " + to + " exists");
    }
    Apply(def, [&](const std::string& name) { return name == from ? to : ""; });
}

void RenameScope(GraphDef& def, const std::string& from, const std::string& to) {
    CheckName(to);
    const std::string prefix = from + "/";
    const std::set<std::string> names = Names(def);
    std::set<std::string> moved;
    for (const std::string& name : names) {
        if (name.rfind(prefix, 0) == 0) {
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
        if (name.rfind(to + "/", 0) == 0 && name.rfind(prefix, 0) != 0) {
            throw EditError(Fault::kExists, "the scope " + to + " has nodes");
        }
    }
    for (const std::string& name : moved) {
        CheckName(name);
    }
    Apply(def, [&](const std::string& name) {
        return name.rfind(prefix, 0) == 0 ? to + "/" + name.substr(prefix.size()) : "";
    });
}

void Check(const GraphDef& def) {
    std::set<std::string> names;
    for (const NodeDef& node : def.node()) {
        CheckName(node.name());
        if (!names.insert(node.name()).second) {
            throw EditError(Fault::kInvalid, "two nodes " + node.name());
        }
    }
    for (const NodeDef& node : def.node()) {
        for (const std::string& name : Referred(node)) {
            if (!names.count(name)) {
                throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
            }
        }
    }
}

bool IsValidName(const std::string& name) {
    if (name.empty() || !(std::isalnum(static_cast<unsigned char>(name[0])) || name[0] == '.')) {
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

} // namespace tfvfs::graph
