#include "cmd/empiricd/inner/files/creating_registry.h"

namespace empiric::cmd::empiricd::inner::files {

    void CreatingRegistry::Add(const std::string& path, const Handle* handle) {
        const std::lock_guard lock(mutex_);
        creating_[path] = handle;
    }

    void CreatingRegistry::Remove(const std::string& path) {
        const std::lock_guard lock(mutex_);
        creating_.erase(path);
    }

    std::optional<size_t> CreatingRegistry::Size(const std::string& path) const {
        const std::lock_guard lock(mutex_);
        const auto it = creating_.find(path);
        if (it == creating_.end()) {
            return std::nullopt;
        }
        const std::lock_guard file(it->second->mutex);

        return it->second->text.size();
    }

}
