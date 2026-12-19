#include "definition.h"

#include <cerrno>
#include <utility>

#include "definition/edit.h"
#include "definition/text.h"
#include "definition/times.h"
#include "layout/layout.h"
#include "tf/status.h"

namespace empiric {
namespace {

int Code(definition::Fault fault) {
    switch (fault) {
        case definition::Fault::kNotFound:
            return ENOENT;
        case definition::Fault::kExists:
            return EEXIST;
        case definition::Fault::kInUse:
            return EBUSY;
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
bool RemoveKeeps(tensorflow::GraphDef& def, const std::string& name) {
    const size_t last = name.rfind('/');
    if (last != std::string::npos && name.substr(last + 1) == layout::kKeep) {
        return false;
    }
    bool removed = false;
    for (size_t slash = name.find('/'); slash != std::string::npos;
         slash = name.find('/', slash + 1)) {
        const std::string keep = name.substr(0, slash + 1) + layout::kKeep;
        try {
            definition::Remove(def, keep);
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

void Definition::Put(const tensorflow::NodeDef& node) {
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

void Definition::Remove(const std::string& name) {
    Commit([&](tensorflow::GraphDef& def) { definition::Remove(def, name); });
}

void Definition::Rename(const std::string& from, const std::string& to) {
    Commit([&](tensorflow::GraphDef& def) {
        definition::Rename(def, from, to);
        RemoveKeeps(def, to);
    });
}

void Definition::RenameScope(const std::string& from, const std::string& to) {
    KeepTemporary(from);
    Commit([&](tensorflow::GraphDef& def) {
        definition::RenameScope(def, from, to);
        RemoveKeeps(def, to);
    });
}

void Definition::MakeScope(const std::string& scope) {
    if (scope == layout::kTemporary) {
        throw ChangeError(EEXIST, "the scope " + scope + " exists: it is always there");
    }
    {
        const std::lock_guard writer(writer_);
        if (definition::IsScope(graph_.nodes, scope)) {
            throw ChangeError(EEXIST, "the scope " + scope + " exists");
        }
    }
    // Another change may come between the two: Put() checks the name again.
    tensorflow::NodeDef keep;
    keep.set_name(scope + "/" + layout::kKeep);
    keep.set_op("NoOp");
    Put(keep);
}

void Definition::RemoveScope(const std::string& scope) {
    KeepTemporary(scope);
    const std::string keep = scope + "/" + layout::kKeep;
    Commit([&](tensorflow::GraphDef& def) {
        const std::string prefix = scope + "/";
        bool found = false;
        for (const tensorflow::NodeDef& node : def.node()) {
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
        definition::Remove(def, keep);
    });
}

void Definition::PutGraph(const tensorflow::GraphDef& def) {
    Commit([&](tensorflow::GraphDef& current) {
        definition::Check(def);
        current = def;
    });
}

void Definition::Touch(const std::string& name, int64_t modify) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    for (tensorflow::NodeDef& node : *def.mutable_node()) {
        if (node.name() == name) {
            (*node.mutable_attr())[definition::kModifyTime].set_i(modify);
            // The checked graph needs no change: the times are not of TensorFlow.
            Finish(def, nullptr);
            return;
        }
    }
    throw ChangeError(ENOENT, "no node " + name);
}

void Definition::Commit(const Edit& edit) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { edit(def); });
    std::unique_ptr<definition::Checked> next;
    try {
        next = std::make_unique<definition::Checked>(def);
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

} // namespace empiric
