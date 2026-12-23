#include "cmd/empiricd/inner/files/mount.h"

#include <cerrno>
#include <exception>
#include <stdexcept>

#include "definition/text.h"
#include "log/log.h"
#include "resources/resources.h"

namespace empiric::cmd::empiricd::inner::files {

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

std::optional<tree::Entry> Find(const Mount& mount, const char* path, bool list) {
    return mount.definition.Read([&](const definition::Graph& graph) {
        return tree::Resolve(graph, mount.info, path, list);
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
    return location.kind == layout::Kind::kGraph || location.kind == layout::Kind::kNode ||
        location.kind == layout::Kind::kFunction;
}

int Change(const std::string& what, const std::string& path, const std::function<void()>& change) {
    const std::string done = what + " " + path;
    try {
        change();
        log::Info(done);
        return 0;
    } catch (const graph::ChangeError& error) {
        log::Error(done + ": " + error.what());
        return -error.code;
    } catch (const resources::Refused& error) {
        log::Error(done + ": " + error.what());
        return -EPERM;
    } catch (const std::exception& error) {
        log::Error(done + ": " + error.what());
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
        throw graph::ChangeError(EINVAL, error.what());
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
        // The path is the name: a name in the text, if any, is not.
        if (handle.location.kind == layout::Kind::kFunction) {
            tensorflow::FunctionDef function =
                Parsed([&] { return definition::ParseFunction(handle.text); });
            function.mutable_signature()->set_name(handle.location.function);
            mount.definition.PutFunction(function);
            return;
        }
        tensorflow::NodeDef node = Parsed([&] { return definition::ParseNode(handle.text); });
        node.set_name(handle.location.name);
        mount.definition.Put(node, handle.location.function);
    });
}

} // namespace empiric::cmd::empiricd::inner::files
