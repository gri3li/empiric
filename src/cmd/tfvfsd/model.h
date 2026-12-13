// The graph of a mount and what runs it: the GraphDef, the only source of
// truth, and a compiled copy of it with a session. Every change goes through
// one Commit(), which keeps the two and the file of the graph alike.
// fuse_new() passes the model to the operations as private_data.

#ifndef TFVFS_CMD_TFVFSD_MODEL_H_
#define TFVFS_CMD_TFVFSD_MODEL_H_

#include <functional>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <string>

#include "graph/graph.h"
#include "runtime/runtime.h"

namespace tfvfs {

// A refused change, with the errno for the file system: ENOENT, EEXIST,
// EBUSY, ENOTEMPTY, EINVAL (TensorFlow refused it), EROFS (no runtime), EIO
// (no save).
struct ChangeError : std::runtime_error {
    ChangeError(int code, const std::string& message)
        : std::runtime_error(message), code(code) {}
    int code;
};

class Model {
public:
    // Reads the graph in `path`, where every change is saved too. Throws
    // std::runtime_error.
    explicit Model(const std::string& path);

    // Compiles the graph to run on `target`, such as "grpc://localhost:2222".
    // Returns "", or why TensorFlow refused it: then the model is read-only.
    std::string Compile(const std::string& target);

    // Calls f(graph) with the graph kept from changing.
    template <typename F>
    auto Read(F&& f) const {
        const std::shared_lock lock(mutex_);
        return f(graph_);
    }

    // The compiled graph; none for a read-only model. A run holds it, so a
    // change may make a new one meanwhile.
    std::shared_ptr<runtime::Runtime> Runtime() const;

    // The changes, each one Commit(); they throw ChangeError.

    // Adds a node, or replaces the node of its name.
    void Put(const tensorflow::NodeDef& node);
    void Remove(const std::string& name);
    void Rename(const std::string& from, const std::string& to);
    void RenameScope(const std::string& from, const std::string& to);
    // Makes a scope with a NoOp "<scope>/.keep", as mkdir does. EEXIST when
    // the scope has nodes.
    void MakeScope(const std::string& scope);
    // Removes a scope whose only node is its "<scope>/.keep", as rmdir does.
    // ENOTEMPTY when it has other nodes.
    void RemoveScope(const std::string& scope);
    // Replaces the whole graph, functions included.
    void PutGraph(const tensorflow::GraphDef& def);

private:
    using Edit = std::function<void(tensorflow::GraphDef&)>;

    // Applies `edit` to a copy of the GraphDef, has TensorFlow check the result
    // in a new runtime, saves it, then puts both in place.
    void Commit(const Edit& edit);
    // Saves `def`, then puts it and `next` in place.
    void Finish(tensorflow::GraphDef& def, std::shared_ptr<runtime::Runtime> next);
    void RequireRuntime() const;

    const std::string path_;
    std::string target_;
    std::string read_only_; // why there is no runtime

    // Writers take it for a whole change, so changes come one by one; readers
    // do not, and only writers change the graph, so a writer reads it freely.
    std::mutex writer_;
    // Readers take it shared; a writer takes it alone to put a change in place.
    mutable std::shared_mutex mutex_;
    graph::Graph graph_;
    std::shared_ptr<runtime::Runtime> runtime_;
};

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_MODEL_H_
