// The GraphDef of a mount and its indexes by name, which point into it: the
// code works with its NodeDefs and FunctionDefs as they are. Not copied or
// moved, so the indexes stay right; every change of `def` is followed by
// Reindex(). Locking is the job of who shares it (Store).

#pragma once

#include <cstdint>
#include <map>
#include <string>

#include "cmd/empiricd/inner/graph/node_times.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    // Nodes by name, with the scopes: "dense/MatMul". Sorted, so the nodes of a
    // scope are next to each other.
    using NodeIndex = std::map<std::string, const tensorflow::NodeDef*>;

    struct FunctionIndex {
        const tensorflow::FunctionDef* def;
        NodeIndex nodes; // of its body
    };

    struct Graph {
        Graph() = default;
        Graph(const Graph&) = delete;
        Graph& operator=(const Graph&) = delete;
        ~Graph() = default;

        // Whether `name` is a scope of `nodes`: some node is in it, such as
        // "dense/MatMul" in "dense". "" is the whole of `nodes`.
        static bool IsScope(const NodeIndex& nodes, const std::string& name);

        // Makes the indexes of `def` anew.
        void Reindex();

        tensorflow::GraphDef def;
        NodeIndex nodes;
        std::map<std::string, FunctionIndex> functions; // by the name of the signature
        // The declarations: the resources that the graph declares, by the name of
        // the resource (inner::definition::Resource), each with the node that
        // declares it; the first one, if two declare one.
        NodeIndex declarations;
        // The time of the file of the graph when it was loaded, in nanoseconds
        // since the epoch: of a node not changed since, and of what is not of the
        // graph, such as the file server.
        int64_t loaded = 0;
        // The time of the last change of the graph: of .empiric/graph.pb and the
        // directories, as a removal changes them too.
        int64_t changed = 0;
        // Of the nodes changed since it was loaded.
        NodeTimes times;
    };

}
