#include "cmd/empiricd/inner/graph/store.h"

#include <mutex>
#include <stdexcept>

#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::graph {

    Store::Store(const std::string& path, const Loader& loader) {
        loader.Load(graph_, path);
        for (const tensorflow::NodeDef& node : graph_.def.node()) {
            if (::empiric::inner::layout::Location::IsTemporary(node.name())) {
                throw std::runtime_error(
                    path + ": a node " + node.name() + " of the scope " +
                    ::empiric::inner::layout::Location::kTemporary +
                    ", which is of the temporary nodes, never saved; rename the scope"
                );
            }
        }
    }

    void Store::Swap(tensorflow::GraphDef& def, int64_t now) {
        const std::unique_lock lock(mutex_);
        graph_.def.Swap(&def);
        graph_.Reindex();
        graph_.changed = now;
    }

}
