#include "model.h"

#include <cerrno>

#include "graph/edit.h"
#include "layout/layout.h"
#include "tf/status.h"

namespace tfvfs {
namespace {

int Code(graph::Fault fault) {
    switch (fault) {
        case graph::Fault::kNotFound:
            return ENOENT;
        case graph::Fault::kExists:
            return EEXIST;
        case graph::Fault::kInUse:
            return EBUSY;
        case graph::Fault::kInvalid:
            break;
    }
    return EINVAL;
}

// Runs a structural edit; its refusal becomes a ChangeError.
void Structural(const std::function<void()>& edit) {
    try {
        edit();
    } catch (const graph::EditError& error) {
        throw ChangeError(Code(error.fault), error.what());
    }
}

} // namespace

Model::Model(const std::string& path)
    : path_(path) {
    graph::Load(graph_, path);
}

std::string Model::Compile(const std::string& target) {
    const std::lock_guard writer(writer_);
    target_ = target;
    try {
        auto compiled = std::make_shared<runtime::Runtime>(graph_.def, target_);
        const std::unique_lock lock(mutex_);
        runtime_ = std::move(compiled);
        read_only_.clear();
    } catch (const tf::Error& error) {
        read_only_ = error.what();
    }
    return read_only_;
}

std::shared_ptr<runtime::Runtime> Model::Runtime() const {
    const std::shared_lock lock(mutex_);
    return runtime_;
}

void Model::RequireRuntime() const {
    if (!runtime_) {
        throw ChangeError(EROFS, "the graph is read-only: " + read_only_);
    }
}

void Model::Put(const tensorflow::NodeDef& node) {
    const std::lock_guard writer(writer_);
    RequireRuntime();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { graph::Put(def, node); });

    std::shared_ptr<runtime::Runtime> next;
    tensorflow::NodeDef canonical;
    if (!graph_.nodes.contains(node.name())) {
        // A new node goes into the running graph, and its session goes on.
        try {
            canonical = runtime_->Extend(node);
        } catch (const tf::Error& error) {
            if (runtime_->Has(node.name())) {
                auto clean = std::make_shared<runtime::Runtime>(graph_.def, target_);
                const std::unique_lock lock(mutex_);
                runtime_ = std::move(clean);
            }
            throw ChangeError(EINVAL, error.what());
        }
        next = runtime_;
    } else {
        // A node in place of another: TensorFlow fills its attributes as for a
        // new one, then checks the whole graph in a new runtime.
        try {
            Structural([&] { graph::Put(def, runtime_->Complete(node)); });
            next = std::make_shared<runtime::Runtime>(def, target_);
            canonical = next->Canonical(node.name());
        } catch (const tf::Error& error) {
            throw ChangeError(EINVAL, error.what());
        }
    }
    graph::Put(def, canonical);
    Finish(def, std::move(next));
}

void Model::Remove(const std::string& name) {
    Commit([&](tensorflow::GraphDef& def) { graph::Remove(def, name); });
}

void Model::Rename(const std::string& from, const std::string& to) {
    Commit([&](tensorflow::GraphDef& def) { graph::Rename(def, from, to); });
}

void Model::RenameScope(const std::string& from, const std::string& to) {
    Commit([&](tensorflow::GraphDef& def) { graph::RenameScope(def, from, to); });
}

void Model::MakeScope(const std::string& scope) {
    {
        const std::lock_guard writer(writer_);
        if (graph::IsScope(graph_.nodes, scope)) {
            throw ChangeError(EEXIST, "the scope " + scope + " exists");
        }
    }
    // Another change may come between the two: Put() checks the name again.
    tensorflow::NodeDef keep;
    keep.set_name(scope + "/" + layout::kKeep);
    keep.set_op("NoOp");
    Put(keep);
}

void Model::RemoveScope(const std::string& scope) {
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
        graph::Remove(def, keep);
    });
}

void Model::PutGraph(const tensorflow::GraphDef& def) {
    Commit([&](tensorflow::GraphDef& current) {
        graph::Check(def);
        current = def;
    });
}

void Model::Commit(const Edit& edit) {
    const std::lock_guard writer(writer_);
    RequireRuntime();
    tensorflow::GraphDef def = graph_.def;
    Structural([&] { edit(def); });
    std::shared_ptr<runtime::Runtime> next;
    try {
        next = std::make_shared<runtime::Runtime>(def, target_);
    } catch (const tf::Error& error) {
        throw ChangeError(EINVAL, error.what());
    }
    Finish(def, std::move(next));
}

void Model::Finish(tensorflow::GraphDef& def, std::shared_ptr<runtime::Runtime> next) {
    try {
        graph::Save(def, path_);
    } catch (const std::exception& error) {
        if (next == runtime_) {
            // Extend() put a node into the running graph: make it as saved.
            auto clean = std::make_shared<runtime::Runtime>(graph_.def, target_);
            const std::unique_lock lock(mutex_);
            runtime_ = std::move(clean);
        }
        throw ChangeError(EIO, std::string("save: ") + error.what());
    }
    const std::unique_lock lock(mutex_);
    graph_.def.Swap(&def); // `def` gets the old graph, freed after the lock
    graph::Reindex(graph_);
    runtime_ = std::move(next);
}

} // namespace tfvfs
