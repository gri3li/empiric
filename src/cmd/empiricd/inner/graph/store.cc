#include "cmd/empiricd/inner/graph/store.h"

#include <mutex>
#include <stdexcept>

#include "inner/definition/edit_error.h"

namespace empiric::cmd::empiricd::inner::graph {

    Store::Store(
        const std::string& path,
        const Loader& loader,
        const ::empiric::inner::definition::Validator& validator
    )
        // Before the read: a change during it is seen as one after it.
        : stamp_(FileStamp::Of(path)) {
        loader.Load(graph_, path);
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
