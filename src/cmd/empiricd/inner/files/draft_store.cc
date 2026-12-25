#include "cmd/empiricd/inner/files/draft_store.h"

#include <utility>
#include <vector>

#include "inner/definition/times.h"

namespace empiric::cmd::empiricd::inner::files {

    std::shared_ptr<DraftStore::Draft> DraftStore::Find(const std::string& path) const {
        const std::lock_guard lock(mutex_);
        const auto it = drafts_.find(path);

        return it == drafts_.end() ? nullptr : it->second;
    }

    std::shared_ptr<DraftStore::Draft> DraftStore::Make(const std::string& path) {
        const auto draft = std::make_shared<Draft>();
        draft->mtime = ::empiric::inner::definition::Times::Now();
        const std::lock_guard lock(mutex_);
        drafts_[path] = draft;

        return draft;
    }

    bool DraftStore::Remove(const std::string& path) {
        const std::lock_guard lock(mutex_);

        return drafts_.erase(path) > 0;
    }

    void DraftStore::Rename(const std::string& from, const std::string& to) {
        const std::lock_guard lock(mutex_);
        auto draft = drafts_.extract(from);
        if (draft.empty()) {
            return;
        }
        drafts_.erase(to);
        draft.key() = to;
        drafts_.insert(std::move(draft));
    }

    void DraftStore::RenameDir(const std::string& from, const std::string& to) {
        const std::string prefix = from + "/";
        const std::lock_guard lock(mutex_);
        std::vector<std::string> paths;
        for (auto it = drafts_.lower_bound(prefix);
             it != drafts_.end() && it->first.starts_with(prefix);
             ++it) {
            paths.push_back(it->first);
        }
        for (const std::string& path : paths) {
            auto draft = drafts_.extract(path);
            draft.key() = to + path.substr(from.size());
            drafts_.insert(std::move(draft));
        }
    }

    bool DraftStore::HasUnder(const std::string& dir) const {
        const std::string prefix = dir + "/";
        const std::lock_guard lock(mutex_);
        const auto it = drafts_.lower_bound(prefix);

        return it != drafts_.end() && it->first.starts_with(prefix);
    }

    std::set<std::string> DraftStore::Names(const std::string& dir) const {
        const std::string prefix = dir + "/";
        std::set<std::string> names;
        const std::lock_guard lock(mutex_);
        for (auto it = drafts_.lower_bound(prefix);
             it != drafts_.end() && it->first.starts_with(prefix);
             ++it) {
            const std::string rest = it->first.substr(prefix.size());
            names.insert(rest.substr(0, rest.find('/')));
        }

        return names;
    }

}
