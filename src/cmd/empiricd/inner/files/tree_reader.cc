#include "cmd/empiricd/inner/files/tree_reader.h"

#include <set>

#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    std::optional<Entry> TreeReader::Find(const char* path, bool list) const {
        committer_.Refresh();
        std::optional<Entry> entry = store_.Read([&](const graph::Graph& graph) {
            return builder_.Build(graph, path, list);
        });
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (!location ||
            (location->kind != ::empiric::inner::layout::Kind::kScope &&
             location->kind != ::empiric::inner::layout::Kind::kFunctionDir &&
             location->kind != ::empiric::inner::layout::Kind::kFunctionDraft)) {
            return entry;
        }
        if (entry) {
            if (list) {
                std::set<std::string> names = drafts_.Names(path);
                names.insert(entry->names.begin(), entry->names.end());
                entry->names.assign(names.begin(), names.end());
            }

            return entry;
        }
        if (const std::shared_ptr<DraftStore::Draft> draft = drafts_.Find(path)) {
            const std::lock_guard lock(draft->mutex);

            return Entry{S_IFREG | 0644, draft->text, {}, draft->mtime, draft->mtime};
        }
        // A scope with no node left is there while it has drafts; a function is not.
        if (location->kind != ::empiric::inner::layout::Kind::kScope || !drafts_.HasUnder(path)) {
            return std::nullopt;
        }
        const std::set<std::string> names = list ? drafts_.Names(path) : std::set<std::string>{};

        return Entry{S_IFDIR | 0755, "", {names.begin(), names.end()}};
    }

    std::optional<tensorflow::NodeDef> TreeReader::Declaration(const std::string& name) const {
        committer_.Refresh();

        return store_.Read([&](const graph::Graph& graph) -> std::optional<tensorflow::NodeDef> {
            const auto it = graph.declarations.find(name);
            if (it == graph.declarations.end()) {
                return std::nullopt;
            }

            return *it->second;
        });
    }

}
