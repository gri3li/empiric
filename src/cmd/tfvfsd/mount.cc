#include "mount.h"

#include <cerrno>
#include <cstdio>
#include <exception>

#include "data/data.h"
#include "google/protobuf/text_format.h"

namespace tfvfs {

void Mount::Creating(const std::string& path, const Handle* handle) {
    const std::lock_guard lock(mutex_);
    creating_[path] = handle;
}

void Mount::Created(const std::string& path) {
    const std::lock_guard lock(mutex_);
    creating_.erase(path);
}

std::optional<size_t> Mount::CreatingSize(const std::string& path) const {
    const std::lock_guard lock(mutex_);
    const auto it = creating_.find(path);
    if (it == creating_.end()) {
        return std::nullopt;
    }
    const std::lock_guard file(it->second->mutex);
    return it->second->text.size();
}

Mount& GetMount() {
    return *static_cast<Mount*>(fuse_get_context()->private_data);
}

std::optional<tree::Entry> Find(const Mount& mount, const char* path, bool list) {
    return mount.schema.Read([&](const schema::Graph& graph) {
        return tree::Resolve(graph, mount.target, path, list);
    });
}

std::optional<tensorflow::NodeDef> Declaration(const Mount& mount, const std::string& name) {
    return mount.schema.Read([&](const schema::Graph& graph) -> std::optional<tensorflow::NodeDef> {
        const auto it = graph.resources.find(name);
        if (it == graph.resources.end()) {
            return std::nullopt;
        }
        return *it->second; // a copy: the data is asked without the lock
    });
}

Handle* GetHandle(const fuse_file_info* info) {
    // FUSE keeps the handle of a file as an integer.
    // NOLINTNEXTLINE(performance-no-int-to-ptr)
    return reinterpret_cast<Handle*>(info->fh);
}

bool IsWritable(const layout::Location& location) {
    return location.kind == layout::Kind::kGraph ||
        (location.kind == layout::Kind::kNode && location.function.empty());
}

bool InFunctions(const layout::Location& location) {
    return location.kind == layout::Kind::kFunctions || location.kind == layout::Kind::kFunction ||
        !location.function.empty();
}

int Change(const std::string& what, const std::string& path, const std::function<void()>& change) {
    try {
        change();
        return 0;
    } catch (const ChangeError& error) {
        std::fprintf(stderr, "tfvfsd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -error.code;
    } catch (const data::Refused& error) {
        std::fprintf(stderr, "tfvfsd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -EPERM;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "tfvfsd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -EIO;
    }
}

int Commit(Mount& mount, Handle& handle, bool written_only) {
    const std::lock_guard lock(handle.mutex);
    if (!handle.dirty || (written_only && !handle.written)) {
        return 0;
    }
    // Committed or refused, the text is done with: close() gives the answer.
    handle.dirty = false;
    handle.written = false;
    return Change("write", handle.path, [&] {
        if (handle.location.kind == layout::Kind::kGraph) {
            tensorflow::GraphDef def;
            if (!google::protobuf::TextFormat::ParseFromString(handle.text, &def)) {
                throw ChangeError(EINVAL, "not a GraphDef in the text format");
            }
            mount.schema.PutGraph(def);
            return;
        }
        tensorflow::NodeDef node;
        if (!google::protobuf::TextFormat::ParseFromString(handle.text, &node)) {
            throw ChangeError(EINVAL, "not a NodeDef in the text format");
        }
        // The path is the name: `name:` in the text, if any, is not.
        node.set_name(handle.location.name);
        mount.schema.Put(node);
    });
}

} // namespace tfvfs
