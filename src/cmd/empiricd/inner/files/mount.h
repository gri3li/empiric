// What the operations of FUSE share: the definition, the address of the server
// that has the resources, and the open files. fuse_new() passes the mount to them
// as private_data.
//
// A file open for writing keeps its text in its handle; close() commits it
// (flush): a node, or the whole graph for graph.pbtxt. Nothing else is kept
// besides the graph: a file being made exists only until it is closed.
//
// A shell opens `> file`, moves it to stdout with dup2() and closes the first
// descriptor before it writes: a flush with nothing written commits nothing,
// or `cat g > graph.pbtxt` would save an empty graph first. Such a file, only
// emptied by O_TRUNC, is committed at its last close (release).

#pragma once

#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/inner/graph/definition.h"
#include "layout/layout.h"
#include "tree/tree.h"

namespace empiric::cmd::empiricd::inner::files {

// An open file: its text, from the open on. A file open for reading keeps
// the text it had at open(), so one read sees one version of the graph, as a
// file replaced by rename() keeps its text for those who opened it.
struct Handle {
    mutable std::mutex mutex;
    std::string path;
    layout::Location location;
    std::string text; // the whole file: as at open(), or as written so far
    bool reading = false; // open for reading: nothing to commit
    bool dirty = false; // changed since the last commit, by O_TRUNC too
    bool written = false; // by write() or truncate(), not by O_TRUNC alone
};

class Mount {
public:
    Mount(graph::Definition& definition, tree::Info info)
        : definition(definition)
        , info(std::move(info)) {}

    graph::Definition& definition;
    // The files of .empiric/: info.server is the server of the resources,
    // "grpc://localhost:<port>".
    const tree::Info info;

    // A file made by create() is there for its opener until release().
    void Creating(const std::string& path, const Handle* handle);
    void Created(const std::string& path);
    // The size of a file being made; none if `path` is no such file.
    std::optional<size_t> CreatingSize(const std::string& path) const;

private:
    mutable std::mutex mutex_;
    std::map<std::string, const Handle*> creating_;
};

// The entry of the tree at `path`, from the graph as it is now.
std::optional<tree::Entry> Find(const Mount& mount, const char* path, bool list = false);

// The handle of an open file; none for a directory.
Handle* GetHandle(const fuse_file_info* info);

// Whether a file of the tree may be written: a node, of the graph or of a
// body, the file of a function, or graph.pbtxt.
bool IsWritable(const layout::Location& location);

// The resource `name` of resources/ and the node that declares it; none if
// the definition declares no such resource.
std::optional<tensorflow::NodeDef> Declaration(const Mount& mount, const std::string& name);

// Runs a change of the definition or the resources. Returns 0, or -errno and logs why.
int Change(const std::string& what, const std::string& path, const std::function<void()>& change);

// Commits the text of `handle` if it changed: Put() of the node named by the
// path, PutFunction() for the file of a function, or PutGraph() for
// graph.pbtxt. With `written_only`, only if it was
// written to. Returns 0 or -errno.
int Commit(Mount& mount, Handle& handle, bool written_only = false);

} // namespace empiric::cmd::empiricd::inner::files
