// The definition of a mount: the GraphDef, the truth of what to compute
// (docs/architecture.md), with its indexes. Only Committer changes it.

#pragma once

#include <concepts>
#include <cstdint>
#include <optional>
#include <shared_mutex>
#include <string>

#include "cmd/empiricd/inner/graph/graph.h"
#include "inner/definition/validator.h"
#include "inner/source/loader.h"
#include "inner/source/stamp.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Store {
      public:
        // Reads the graph in `path` by `loader`. Throws std::runtime_error when it
        // cannot be read, or when its names cannot be files: a bad one, or one of two
        // nodes. TensorFlow need not accept the rest.
        Store(
            const std::string& path,
            const ::empiric::inner::source::Loader& loader,
            const ::empiric::inner::definition::Validator& validator
        );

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

        // Sets the time of a node, of the graph or of the body of `function`.
        void Touch(const std::string& name, const std::string& function, int64_t time);

        // The version of the file that was read at the start.
        const std::optional<::empiric::inner::source::Stamp>& stamp() const { return stamp_; }

      private:
        // Readers take it shared; Swap() takes it alone.
        mutable std::shared_mutex mutex_;
        Graph graph_;
        std::optional<::empiric::inner::source::Stamp> stamp_;
    };

}
