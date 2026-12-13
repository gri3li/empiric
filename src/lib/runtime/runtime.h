// A compiled graph: a TF_Graph that TensorFlow checked, and a session on it.
// It is made from a GraphDef and follows it; the GraphDef stays the source of
// truth.

#ifndef TFVFS_RUNTIME_RUNTIME_H_
#define TFVFS_RUNTIME_RUNTIME_H_

#include <string>

#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace tfvfs::runtime {

class Runtime {
public:
    // Imports `def` into a new TF_Graph, which checks every node, and opens a
    // session on `target`: "grpc://localhost:<port>" for a server, "" for one
    // in this process. Throws tf::Error.
    Runtime(const tensorflow::GraphDef& def, const std::string& target);
    ~Runtime();
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;

    // Adds `node` to the graph with TF_NewOperation: TensorFlow checks it by
    // the registry of operations, infers its shapes and fills the default
    // attributes. The session runs it with no restart. Returns the node as
    // TensorFlow keeps it. Throws tf::Error and leaves the graph as it was.
    tensorflow::NodeDef Extend(const tensorflow::NodeDef& node);

    // `node` as Extend() would give it, but without adding it: TensorFlow
    // checks it and fills its attributes in a scratch graph, where each input
    // is a placeholder of the type and the shape of that output here. For a
    // node that replaces another, which Extend() cannot do. Throws tf::Error.
    tensorflow::NodeDef Complete(const tensorflow::NodeDef& node) const;

    // Whether the graph has the node `name`. After Extend() failed, it tells
    // whether the node got in anyway, and the graph must be made anew.
    bool Has(const std::string& name) const;

    // The node `name` as TensorFlow keeps it. Throws tf::Error.
    tensorflow::NodeDef Canonical(const std::string& name) const;

    TF_Graph* graph() const { return graph_; }
    TF_Session* session() const { return session_; }

private:
    TF_Graph* graph_;
    TF_Session* session_ = nullptr;
};

} // namespace tfvfs::runtime

#endif // TFVFS_RUNTIME_RUNTIME_H_
