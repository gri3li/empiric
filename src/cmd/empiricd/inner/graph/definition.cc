#include "cmd/empiricd/inner/graph/definition.h"

#include <cerrno>
#include <utility>

#include "definition/edit.h"
#include "definition/text.h"
#include "definition/times.h"
#include "layout/layout.h"
#include "tf/status.h"

namespace empiric::cmd::empiricd::inner::graph {
namespace {

int Code(definition::Fault fault) {
    switch (fault) {
        case definition::Fault::kNotFound:
            return ENOENT;
        case definition::Fault::kExists:
            return EEXIST;
        case definition::Fault::kInUse:
            return EBUSY;
        case definition::Fault::kNotEmpty:
            return ENOTEMPTY;
        case definition::Fault::kInvalid:
            break;
    }
    return EINVAL;
}

// Runs a structural edit; its refusal becomes a ChangeError.
void Structural(const std::function<void()>& edit) {
    try {
        edit();
    } catch (const definition::EditError& error) {
        throw ChangeError(Code(error.fault), error.what());
    }
}

// Refuses a change that would remove or move nodes/tmp/: the tree shows it
// always, with no node in the graph to keep it.
void KeepTemporary(const std::string& scope) {
    if (scope == layout::kTemporary) {
        throw ChangeError(
            EBUSY,
            std::string(layout::kTemporary) + " is the scope of the temporary nodes, always there"
        );
    }
}

// The persistent part of a graph as it is saved: two alike save the same.
std::string SavedText(const tensorflow::GraphDef& def) {
    return definition::GraphText(definition::Persistent(def), true);
}

// Removes the NoOps .keep that mkdir made in the scopes above `name`, a node
// just written or moved there, or a scope moved there: it keeps them now.
// A .keep removes none, so mkdir -p keeps every scope it makes, and a .keep
// that another node takes as an input stays. Whether one went.
bool RemoveKeeps(
    tensorflow::GraphDef& def,
    const std::string& name,
    const std::string& function = ""
) {
    const size_t last = name.rfind('/');
    if (last != std::string::npos && name.substr(last + 1) == layout::kKeep) {
        return false;
    }
    bool removed = false;
    for (size_t slash = name.find('/'); slash != std::string::npos;
         slash = name.find('/', slash + 1)) {
        const std::string keep = name.substr(0, slash + 1) + layout::kKeep;
        try {
            definition::Remove(def, keep, function);
            removed = true;
        } catch (const definition::EditError& error) {
            // Not there, or an input of another node: it stays.
            if (error.fault != definition::Fault::kNotFound &&
                error.fault != definition::Fault::kInUse) {
                throw;
            }
        }
    }
    return removed;
}

// The nodes of an area: of the graph, or of the body of `function`; ENOENT
// for no such function.
const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>&
NodesOf(const tensorflow::GraphDef& def, const std::string& function) {
    if (function.empty()) {
        return def.node();
    }
    for (const tensorflow::FunctionDef& f : def.library().function()) {
        if (f.signature().name() == function) {
            return f.node_def();
        }
    }
    throw ChangeError(ENOENT, "no function " + function);
}

// A function cannot take the name of an op: TensorFlow would refuse the
// graph, and the name is taken, as by a function.
void NotAnOp(const std::string& name) {
    if (definition::IsOp(name)) {
        throw ChangeError(EEXIST, name + " is an op of TensorFlow");
    }
}

} // namespace

Definition::Definition(const std::string& path, Saved saved)
    : path_(path)
    , saved_(std::move(saved)) {
    definition::Load(graph_, path);
    for (const tensorflow::NodeDef& node : graph_.def.node()) {
        if (layout::IsTemporary(node.name())) {
            throw std::runtime_error(
                path + ": a node " + node.name() + " of the scope " + layout::kTemporary +
                ", which is of the temporary nodes, never saved; rename the scope"
            );
        }
    }
    try {
        checked_ = std::make_unique<definition::Checked>(graph_.def);
    } catch (const tf::Error& error) {
        read_only_ = error.what();
    }
}

void Definition::RequireChecked() const {
    if (!checked_) {
        throw ChangeError(EROFS, "the graph is read-only: " + read_only_);
    }
}

void Definition::Put(const tensorflow::NodeDef& node, const std::string& function) {
    if (!function.empty()) {
        // A body has no checked graph of its own to extend: the whole graph
        // is checked anew, and the function by a call.
        Commit(
            [&](tensorflow::GraphDef& def) {
                definition::Put(def, node, function);
                RemoveKeeps(def, node.name(), function);
            },
            function
        );
        return;
    }
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { definition::Put(def, node); });
    const bool removed = RemoveKeeps(def, node.name());

    std::unique_ptr<definition::Checked> next;
    tensorflow::NodeDef canonical;
    if (!graph_.nodes.contains(node.name()) && !removed) {
        // A new node goes into the checked graph as it is: no new one is made.
        try {
            canonical = checked_->Extend(node);
        } catch (const tf::Error& error) {
            if (checked_->Has(node.name())) {
                checked_ = std::make_unique<definition::Checked>(graph_.def);
            }
            throw ChangeError(EINVAL, error.what());
        }
    } else {
        // A node in place of another, or one that took the place of a .keep,
        // which Extend() cannot remove: TensorFlow fills its attributes as for
        // a new one, then checks the whole graph in a new checked graph.
        try {
            Structural([&] { definition::Put(def, checked_->Complete(node)); });
            next = std::make_unique<definition::Checked>(def);
            canonical = next->Canonical(node.name());
        } catch (const tf::Error& error) {
            throw ChangeError(EINVAL, error.what());
        }
    }
    definition::Put(def, canonical);
    Finish(def, std::move(next));
}

void Definition::Remove(const std::string& name, const std::string& function) {
    Commit([&](tensorflow::GraphDef& def) { definition::Remove(def, name, function); }, function);
}

void Definition::Rename(
    const std::string& from,
    const std::string& to,
    const std::string& function
) {
    Commit(
        [&](tensorflow::GraphDef& def) {
            definition::Rename(def, from, to, function);
            RemoveKeeps(def, to, function);
        },
        function
    );
}

void Definition::RenameScope(
    const std::string& from,
    const std::string& to,
    const std::string& function
) {
    if (function.empty()) {
        KeepTemporary(from);
    }
    Commit(
        [&](tensorflow::GraphDef& def) {
            definition::RenameScope(def, from, to, function);
            RemoveKeeps(def, to, function);
        },
        function
    );
}

void Definition::MakeScope(const std::string& scope, const std::string& function) {
    if (function.empty() && scope == layout::kTemporary) {
        throw ChangeError(EEXIST, "the scope " + scope + " exists: it is always there");
    }
    {
        const std::lock_guard writer(writer_);
        const definition::NodeIndex* nodes = &graph_.nodes;
        if (!function.empty()) {
            const auto it = graph_.functions.find(function);
            if (it == graph_.functions.end()) {
                throw ChangeError(ENOENT, "no function " + function);
            }
            nodes = &it->second.nodes;
        }
        if (definition::IsScope(*nodes, scope)) {
            throw ChangeError(EEXIST, "the scope " + scope + " exists");
        }
    }
    // Another change may come between the two: Put() checks the name again.
    tensorflow::NodeDef keep;
    keep.set_name(scope + "/" + layout::kKeep);
    keep.set_op("NoOp");
    Put(keep, function);
}

void Definition::RemoveScope(const std::string& scope, const std::string& function) {
    if (function.empty()) {
        KeepTemporary(scope);
    }
    const std::string keep = scope + "/" + layout::kKeep;
    Commit(
        [&](tensorflow::GraphDef& def) {
            const std::string prefix = scope + "/";
            bool found = false;
            for (const tensorflow::NodeDef& node : NodesOf(def, function)) {
                if (node.name().starts_with(prefix)) {
                    found = true;
                    if (node.name() != keep) {
                        throw ChangeError(ENOTEMPTY, "the scope " + scope + " has " + node.name());
                    }
                }
            }
            if (!found) {
                throw ChangeError(ENOENT, "no scope " + scope);
            }
            definition::Remove(def, keep, function);
        },
        function
    );
}

void Definition::MakeFunction(const std::string& name) {
    NotAnOp(name);
    Commit([&](tensorflow::GraphDef& def) { definition::MakeFunction(def, name); }, name);
}

void Definition::PutFunction(const tensorflow::FunctionDef& function) {
    const std::string& name = function.signature().name();
    Commit([&](tensorflow::GraphDef& def) { definition::PutFunction(def, function); }, name);
}

void Definition::RemoveFunction(const std::string& name) {
    Commit([&](tensorflow::GraphDef& def) { definition::RemoveFunction(def, name); });
}

void Definition::RenameFunction(const std::string& from, const std::string& to) {
    NotAnOp(to);
    Commit([&](tensorflow::GraphDef& def) { definition::RenameFunction(def, from, to); }, to);
}

void Definition::PutGraph(const tensorflow::GraphDef& def) {
    Commit([&](tensorflow::GraphDef& current) {
        definition::Check(def);
        current = def;
    });
}

void Definition::Touch(const std::string& name, int64_t modify, const std::string& function) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    auto* nodes = def.mutable_node();
    if (!function.empty()) {
        nodes = nullptr;
        for (tensorflow::FunctionDef& f : *def.mutable_library()->mutable_function()) {
            if (f.signature().name() == function) {
                nodes = f.mutable_node_def();
            }
        }
        if (!nodes) {
            throw ChangeError(ENOENT, "no function " + function);
        }
    }
    for (tensorflow::NodeDef& node : *nodes) {
        if (node.name() == name) {
            (*node.mutable_attr())[definition::kModifyTime].set_i(modify);
            // The checked graph needs no change: the times are not of TensorFlow.
            Finish(def, nullptr);
            return;
        }
    }
    throw ChangeError(ENOENT, "no node " + name);
}

void Definition::Commit(const Edit& edit, const std::string& function) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { edit(def); });
    std::unique_ptr<definition::Checked> next;
    try {
        next = std::make_unique<definition::Checked>(def);
        if (!function.empty()) {
            definition::CheckFunction(def, function);
        }
    } catch (const tf::Error& error) {
        throw ChangeError(EINVAL, error.what());
    }
    Finish(def, std::move(next));
}

void Definition::Finish(tensorflow::GraphDef& def, std::unique_ptr<definition::Checked> next) {
    const int64_t now = definition::Now();
    definition::Stamp(def, graph_.def, now);
    // The file and TensorBoard get the graph without nodes/tmp/: a change of
    // temporary nodes alone saves nothing.
    const bool persistent = SavedText(def) != SavedText(graph_.def);
    try {
        if (persistent) {
            definition::Save(definition::Persistent(def), path_);
        }
    } catch (const std::exception& error) {
        if (!next) {
            // Extend() put a node into the checked graph: make it as saved.
            checked_ = std::make_unique<definition::Checked>(graph_.def);
        }
        throw ChangeError(EIO, std::string("save: ") + error.what());
    }
    {
        const std::unique_lock lock(mutex_);
        graph_.def.Swap(&def); // `def` gets the old graph, freed after the lock
        definition::Reindex(graph_);
        graph_.changed = now;
    }
    if (next) {
        checked_ = std::move(next);
    }
    // Under writer_, so in the order of the saves; graph_ changes only here.
    if (saved_ && persistent) {
        saved_(definition::Persistent(graph_.def));
    }
}

} // namespace empiric::cmd::empiricd::inner::graph
