// The definition of a mount: the GraphDef, the truth of what to compute
// (docs/architecture.md), and a copy of it that TensorFlow checked. Every
// change goes through one Commit(), which keeps the two and the file of the
// graph alike. The mount (mount.h) gives it to the operations of FUSE.

#pragma once

#include <concepts>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <string>

#include "definition/check.h"
#include "definition/definition.h"

namespace empiric::cmd::empiricd::inner::graph {

// A refused change, with the errno for the file system: ENOENT, EEXIST,
// EBUSY, ENOTEMPTY, EINVAL (TensorFlow refused it), EROFS (read-only), EIO
// (no save).
struct ChangeError : std::runtime_error {
    ChangeError(int code, const std::string& message)
        : std::runtime_error(message)
        , code(code) {}

    int code;
};

class Definition {
public:
    // Called with the graph after each save, in the order of the saves, such
    // as to write it for TensorBoard; without its temporary nodes, as saved.
    // It must not throw: the change is made.
    using Saved = std::function<void(const tensorflow::GraphDef&)>;

    // Reads the graph in `path`, where every change is saved too, and has
    // TensorFlow check it. Throws std::runtime_error when it cannot be read,
    // or has a node of tmp/, the scope of the temporary nodes: they live here
    // only and are never saved, so a change of them alone writes no file.
    // nodes/tmp/ is always there (tree.h): it cannot be made, removed or
    // moved, EEXIST and EBUSY.
    explicit Definition(const std::string& path, Saved saved = {});

    // "", or why TensorFlow refused the graph: then the definition is read-only.
    const std::string& ReadOnly() const { return read_only_; }

    // Calls f(graph) with the graph kept from changing.
    template <std::invocable<const definition::Graph&> F>
    auto Read(F&& f) const {
        const std::shared_lock lock(mutex_);
        return f(graph_);
    }

    // The changes, each one Commit(); they throw ChangeError.
    //
    // A change of nodes is in an area: the graph, or with `function` the body
    // of that function, as in definition/edit.h. TensorFlow checks a body only
    // where a node calls it, so a change of a body, or of a function, has
    // the function checked by a call of its own too (CheckFunction()).

    // Adds a node, or replaces the node of its name. It removes the NoOps
    // .keep of the scopes above it, unless it is a .keep: it keeps them.
    void Put(const tensorflow::NodeDef& node, const std::string& function = "");
    void Remove(const std::string& name, const std::string& function = "");
    // A rename removes the NoOps .keep of the scopes above `to`: the node or
    // the scope moved there keeps them.
    void Rename(const std::string& from, const std::string& to, const std::string& function = "");
    void
    RenameScope(const std::string& from, const std::string& to, const std::string& function = "");
    // Makes a scope with a NoOp "<scope>/.keep", as mkdir does. EEXIST when
    // the scope has nodes.
    void MakeScope(const std::string& scope, const std::string& function = "");
    // Removes a scope whose only node is its "<scope>/.keep", as rmdir does.
    // ENOTEMPTY when it has other nodes.
    void RemoveScope(const std::string& scope, const std::string& function = "");

    // A function of the library, as mkdir, the write of its file, rmdir and
    // mv of its directory do. ENOTEMPTY for the removal of a function with a
    // body, EBUSY of one that is called.
    void MakeFunction(const std::string& name);
    void PutFunction(const tensorflow::FunctionDef& function);
    void RemoveFunction(const std::string& name);
    void RenameFunction(const std::string& from, const std::string& to);
    // Replaces the whole graph, functions included.
    void PutGraph(const tensorflow::GraphDef& def);
    // Sets the _mtime of a node, as utimens does, in nanoseconds since the
    // epoch; its _ctime becomes now. Nothing else of the node changes, so
    // TensorFlow does not check it again.
    void Touch(const std::string& name, int64_t modify, const std::string& function = "");

private:
    using Edit = std::function<void(tensorflow::GraphDef&)>;

    // Applies `edit` to a copy of the GraphDef, has TensorFlow check the result
    // in a new checked graph, and the function `function` if any by a call of
    // its own, saves it, then puts both in place.
    void Commit(const Edit& edit, const std::string& function = "");
    // Sets the times of the nodes of `def` (definition/times.h), saves it,
    // then puts it and `next` in place. No `next`: checked_ took
    // the change itself, by Extend().
    void Finish(tensorflow::GraphDef& def, std::unique_ptr<definition::Checked> next);
    void RequireChecked() const;

    const std::string path_;
    const Saved saved_;
    std::string read_only_; // why there is no checked graph

    // Writers take it for a whole change, so changes come one by one; readers
    // do not, and only writers change the graph, so a writer reads it freely.
    std::mutex writer_;
    // Readers take it shared; a writer takes it alone to put a change in place.
    mutable std::shared_mutex mutex_;
    definition::Graph graph_;
    // The graph as TensorFlow checked it; none for a read-only definition. Only
    // writers use it, under writer_.
    std::unique_ptr<definition::Checked> checked_;
};

} // namespace empiric::cmd::empiricd::inner::graph
