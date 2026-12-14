#include "schema.h"

#include <cerrno>

#include "layout/layout.h"
#include "schema/edit.h"
#include "tf/status.h"

namespace tfvfs {
namespace {

int Code(schema::Fault fault) {
    switch (fault) {
        case schema::Fault::kNotFound:
            return ENOENT;
        case schema::Fault::kExists:
            return EEXIST;
        case schema::Fault::kInUse:
            return EBUSY;
        case schema::Fault::kInvalid:
            break;
    }
    return EINVAL;
}

// Runs a structural edit; its refusal becomes a ChangeError.
void Structural(const std::function<void()>& edit) {
    try {
        edit();
    } catch (const schema::EditError& error) {
        throw ChangeError(Code(error.fault), error.what());
    }
}

} // namespace

Schema::Schema(const std::string& path)
    : path_(path) {
    schema::Load(graph_, path);
    try {
        checked_ = std::make_unique<schema::Checked>(graph_.def);
    } catch (const tf::Error& error) {
        read_only_ = error.what();
    }
}

void Schema::RequireChecked() const {
    if (!checked_) {
        throw ChangeError(EROFS, "the graph is read-only: " + read_only_);
    }
}

void Schema::Put(const tensorflow::NodeDef& node) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { schema::Put(def, node); });

    std::unique_ptr<schema::Checked> next;
    tensorflow::NodeDef canonical;
    if (!graph_.nodes.contains(node.name())) {
        // A new node goes into the checked graph as it is: no new one is made.
        try {
            canonical = checked_->Extend(node);
        } catch (const tf::Error& error) {
            if (checked_->Has(node.name())) {
                checked_ = std::make_unique<schema::Checked>(graph_.def);
            }
            throw ChangeError(EINVAL, error.what());
        }
    } else {
        // A node in place of another: TensorFlow fills its attributes as for a
        // new one, then checks the whole graph in a new checked graph.
        try {
            Structural([&] { schema::Put(def, checked_->Complete(node)); });
            next = std::make_unique<schema::Checked>(def);
            canonical = next->Canonical(node.name());
        } catch (const tf::Error& error) {
            throw ChangeError(EINVAL, error.what());
        }
    }
    schema::Put(def, canonical);
    Finish(def, std::move(next));
}

void Schema::Remove(const std::string& name) {
    Commit([&](tensorflow::GraphDef& def) { schema::Remove(def, name); });
}

void Schema::Rename(const std::string& from, const std::string& to) {
    Commit([&](tensorflow::GraphDef& def) { schema::Rename(def, from, to); });
}

void Schema::RenameScope(const std::string& from, const std::string& to) {
    Commit([&](tensorflow::GraphDef& def) { schema::RenameScope(def, from, to); });
}

void Schema::MakeScope(const std::string& scope) {
    {
        const std::lock_guard writer(writer_);
        if (schema::IsScope(graph_.nodes, scope)) {
            throw ChangeError(EEXIST, "the scope " + scope + " exists");
        }
    }
    // Another change may come between the two: Put() checks the name again.
    tensorflow::NodeDef keep;
    keep.set_name(scope + "/" + layout::kKeep);
    keep.set_op("NoOp");
    Put(keep);
}

void Schema::RemoveScope(const std::string& scope) {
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
        schema::Remove(def, keep);
    });
}

void Schema::PutGraph(const tensorflow::GraphDef& def) {
    Commit([&](tensorflow::GraphDef& current) {
        schema::Check(def);
        current = def;
    });
}

void Schema::Commit(const Edit& edit) {
    const std::lock_guard writer(writer_);
    RequireChecked();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { edit(def); });
    std::unique_ptr<schema::Checked> next;
    try {
        next = std::make_unique<schema::Checked>(def);
    } catch (const tf::Error& error) {
        throw ChangeError(EINVAL, error.what());
    }
    Finish(def, std::move(next));
}

void Schema::Finish(tensorflow::GraphDef& def, std::unique_ptr<schema::Checked> next) {
    try {
        schema::Save(def, path_);
    } catch (const std::exception& error) {
        if (!next) {
            // Extend() put a node into the checked graph: make it as saved.
            checked_ = std::make_unique<schema::Checked>(graph_.def);
        }
        throw ChangeError(EIO, std::string("save: ") + error.what());
    }
    {
        const std::unique_lock lock(mutex_);
        graph_.def.Swap(&def); // `def` gets the old graph, freed after the lock
        schema::Reindex(graph_);
    }
    if (next) {
        checked_ = std::move(next);
    }
}

} // namespace tfvfs
