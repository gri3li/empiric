#include "cmd/empiricd/inner/graph/store.h"

#include <mutex>
#include <stdexcept>
#include <utility>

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

    void Store::Swap(tensorflow::GraphDef& def, int64_t now) {
        // Before the lock: only the one writer, who calls this, changes the graph.
        NodeTimes times = graph_.times;
        times.Update(graph_.def, def, now);
        const std::unique_lock lock(mutex_);
        graph_.def.Swap(&def);
        graph_.Reindex();
        graph_.changed = now;
        std::swap(graph_.times, times);
    }

    void Store::Touch(const std::string& name, const std::string& function, int64_t time) {
        const std::unique_lock lock(mutex_);
        graph_.times.Set(name, function, time);
    }

}
