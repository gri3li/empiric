#include "mount.h"

#include <cerrno>
#include <cstdio>
#include <exception>
#include <stdexcept>

#include "definition/text.h"
#include "resources/resources.h"

namespace empiric {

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
    return mount.definition.Read([&](const definition::Graph& graph) {
        return tree::Resolve(graph, mount.target, path, list);
    });
}

std::optional<tensorflow::NodeDef> Declaration(const Mount& mount, const std::string& name) {
    return mount.definition.Read(
        [&](const definition::Graph& graph) -> std::optional<tensorflow::NodeDef> {
            const auto it = graph.declarations.find(name);
            if (it == graph.declarations.end()) {
                return std::nullopt;
            }
            return *it->second; // a copy: the server is asked without the lock
        }
    );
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
        std::fprintf(stderr, "empiricd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -error.code;
    } catch (const resources::Refused& error) {
        std::fprintf(stderr, "empiricd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -EPERM;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "empiricd: %s %s: %s\n", what.c_str(), path.c_str(), error.what());
        return -EIO;
    }
}

namespace {

// The message of a written text; a text that is none is refused with EINVAL.
template <class Parse>
auto Parsed(const Parse& parse) {
    try {
        return parse();
    } catch (const std::invalid_argument& error) {
        throw ChangeError(EINVAL, error.what());
    }
}

} // namespace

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
            mount.definition.PutGraph(Parsed([&] { return definition::ParseGraph(handle.text); }));
            return;
        }
        tensorflow::NodeDef node = Parsed([&] { return definition::ParseNode(handle.text); });
        // The path is the name: `name:` in the text, if any, is not.
        node.set_name(handle.location.name);
        mount.definition.Put(node);
    });
}

} // namespace empiric
