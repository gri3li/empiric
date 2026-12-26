#include "cmd/empiricd/inner/graph/store.h"

#include <mutex>
#include <stdexcept>

#include "inner/definition/edit_error.h"

namespace empiric::cmd::empiricd::inner::graph {

    Store::Store(
        const std::string& path,
        const ::empiric::inner::source::Loader& loader,
        const ::empiric::inner::definition::Validator& validator
    )
        // Before the read: a change during it is seen as one after it.
        : stamp_(::empiric::inner::source::Stamp::Of(path)) {
        graph_.def = loader.Load(path);
        graph_.loaded = stamp_ ? stamp_->mtime : 0;
        graph_.changed = graph_.loaded;
        graph_.Reindex();
        try {
            validator.Check(graph_.def);
        } catch (const ::empiric::inner::definition::EditError& error) {
            throw std::runtime_error(path + ": " + error.what());
        }
    }

    void Store::Swap(tensorflow::GraphDef& def, int64_t now, std::optional<int64_t> loaded) {
        const std::unique_lock lock(mutex_);
        graph_.def.Swap(&def);
        graph_.Reindex();
        graph_.changed = now;
        if (loaded) {
            graph_.loaded = *loaded;
        }
    }

}
