// The definition of a mount: the GraphDef, the truth of what to compute
// (docs/architecture.md), with its indexes. Only Committer changes it.

#pragma once

#include <concepts>
#include <cstdint>
#include <shared_mutex>
#include <string>

#include "cmd/empiricd/inner/graph/graph.h"
#include "cmd/empiricd/inner/graph/loader.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Store {
      public:
        // Reads the graph in `path`. Throws std::runtime_error when it cannot be
        // read, or has a node of tmp/, the scope of the temporary nodes: they live
        // here only and are never saved. nodes/tmp/ is always there (tree.h): it
        // cannot be made, removed or moved, EEXIST and EBUSY.
        // `loader` reads it.
        Store(const std::string& path, const Loader& loader);

        // Calls f(graph) with the graph kept from changing.
        template <std::invocable<const Graph&> F>
        auto Read(F&& f) const {
            const std::shared_lock lock(mutex_);

            return f(graph_);
        }

        // The graph with no lock: for the one writer, as only it changes it.
        const Graph& graph() const { return graph_; }

        // Puts `def` in place of the graph, changed at `now`; `def` gets the old
        // one, to be freed after the lock.
        void Swap(tensorflow::GraphDef& def, int64_t now);

      private:
        // Readers take it shared; Swap() takes it alone.
        mutable std::shared_mutex mutex_;
        Graph graph_;
    };

}
