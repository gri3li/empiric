// A prototype: a graph as a read-only file system, a directory per node.
//
//   nodes/y/def          the whole node, as in the GraphDef
//   nodes/y/op           Mul
//   nodes/y/attrs/T      type: DT_FLOAT
//   nodes/y/inputs/0     -> ../../x
//   nodes/y/calls/f      -> ../../../functions/f, when y calls a function
//
//   functions/f/def          the whole function, as in the GraphDef
//   functions/f/signature    its inputs, outputs and attributes
//   functions/f/attrs/<a>    an attribute of the function
//   functions/f/args/x       an input argument
//   functions/f/results/r    -> ../nodes/mul, the source of an output
//   functions/f/nodes/...    the nodes of its body, as in nodes/
//
//   tfvfs <graph> <dir> [options of FUSE]
//
// mounts the GraphDef in <graph> (.pbtxt is text, any other name binary) at
// <dir>; fusermount3 -u <dir> unmounts.

#define FUSE_USE_VERSION 31

#include <fuse.h>
#include <sys/stat.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <exception>
#include <map>
#include <string>
#include <vector>

#include "graph/graph.h"

namespace {

// An entry of the tree: a directory, a file, or a link; `content` is the text
// of a file and the target of a link.
struct Entry {
    mode_t mode;
    std::string content;
};

// The tree, by path. A directory's entries are next to each other in it.
std::map<std::string, Entry> g_tree;

void AddDir(const std::string& path) {
    g_tree[path] = {S_IFDIR | 0555, ""};
}

void AddFile(const std::string& path, const std::string& text) {
    g_tree[path] = {S_IFREG | 0444, text};
}

void AddLink(const std::string& path, const std::string& target) {
    g_tree[path] = {S_IFLNK | 0777, target};
}

// The nodes of the graph or of a function, in the directory `dir`. `root`
// leads from `dir` to the root of the file system.
void AddNodes(
    const std::string& dir,
    const std::vector<tfvfs::Node>& nodes,
    const std::string& root,
    bool in_function
) {
    for (const tfvfs::Node& node : nodes) {
        const std::string path = dir + "/" + node.name;
        // A scope is a directory: "dense/MatMul" is in "dense". `up` leads from
        // a directory of the node, such as inputs/, back to `dir`.
        std::string up = "../../";
        for (size_t slash = node.name.find('/'); slash != std::string::npos;
             slash = node.name.find('/', slash + 1)) {
            g_tree.emplace(dir + "/" + node.name.substr(0, slash), Entry{S_IFDIR | 0555, ""});
            up += "../";
        }
        AddDir(path);
        AddDir(path + "/attrs");
        AddDir(path + "/inputs");
        AddFile(path + "/def", node.definition);
        AddFile(path + "/op", node.op + "\n");
        for (const auto& [name, value] : node.attrs) {
            AddFile(path + "/attrs/" + name, value + "\n");
        }
        // By the number of the input: a node may be an input twice. The link
        // goes to the node or the argument; the number of the output is in
        // `def` only.
        for (size_t i = 0; i < node.inputs.size(); ++i) {
            const std::string& input = node.inputs[i];
            AddLink(
                path + "/inputs/" + std::to_string(i),
                in_function && tfvfs::IsArgument(input) ? up + "../args/" + input
                                                        : up + tfvfs::InputNode(input));
        }
        if (!node.calls.empty()) {
            AddDir(path + "/calls");
            for (const auto& [by, function] : node.calls) {
                AddLink(path + "/calls/" + by, up + root + "functions/" + function);
            }
        }
    }
}

void MakeTree(const tfvfs::Graph& graph) {
    AddDir("/");
    AddDir("/nodes");
    AddDir("/functions");
    AddNodes("/nodes", graph.nodes, "../", false);
    for (const tfvfs::Function& function : graph.functions) {
        const std::string path = "/functions/" + function.name;
        AddDir(path);
        AddDir(path + "/attrs");
        AddDir(path + "/args");
        AddDir(path + "/results");
        AddDir(path + "/nodes");
        AddFile(path + "/def", function.definition);
        AddFile(path + "/signature", function.signature);
        for (const auto& [name, value] : function.attrs) {
            AddFile(path + "/attrs/" + name, value + "\n");
        }
        for (const auto& [name, text] : function.args) {
            AddFile(path + "/args/" + name, text);
        }
        for (const auto& [name, source] : function.results) {
            AddLink(
                path + "/results/" + name,
                tfvfs::IsArgument(source) ? "../args/" + source
                                          : "../nodes/" + tfvfs::InputNode(source));
        }
        AddNodes(path + "/nodes", function.nodes, "../../../", true);
    }
}

// The entry at `path`; null if there is none.
const Entry* Find(const char* path) {
    const auto it = g_tree.find(path);
    return it != g_tree.end() ? &it->second : nullptr;
}

int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
    const Entry* entry = Find(path);
    if (entry == nullptr) {
        return -ENOENT;
    }
    *st = {};
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = static_cast<off_t>(entry->content.size());
    return 0;
}

int ReadDir(
    const char* path,
    void* buffer,
    fuse_fill_dir_t fill,
    off_t,
    fuse_file_info*,
    fuse_readdir_flags
) {
    const Entry* dir = Find(path);
    if (dir == nullptr || !S_ISDIR(dir->mode)) {
        return -ENOENT;
    }
    fill(buffer, ".", nullptr, 0, fuse_fill_dir_flags{});
    fill(buffer, "..", nullptr, 0, fuse_fill_dir_flags{});
    const std::string prefix = std::strcmp(path, "/") == 0 ? "/" : std::string(path) + "/";
    for (auto it = g_tree.lower_bound(prefix);
         it != g_tree.end() && it->first.compare(0, prefix.size(), prefix) == 0;
         ++it) {
        const std::string name = it->first.substr(prefix.size());
        if (!name.empty() && name.find('/') == std::string::npos) {
            fill(buffer, name.c_str(), nullptr, 0, fuse_fill_dir_flags{});
        }
    }
    return 0;
}

int ReadLink(const char* path, char* buffer, size_t size) {
    const Entry* entry = Find(path);
    if (entry == nullptr || !S_ISLNK(entry->mode) || size == 0) {
        return -ENOENT;
    }
    // Cut to the buffer, with the null at the end.
    const size_t n = std::min(size - 1, entry->content.size());
    std::memcpy(buffer, entry->content.data(), n);
    buffer[n] = '\0';
    return 0;
}

int Read(const char* path, char* buffer, size_t size, off_t offset, fuse_file_info*) {
    const Entry* entry = Find(path);
    if (entry == nullptr) {
        return -ENOENT;
    }
    const size_t length = entry->content.size();
    const size_t from = std::min(static_cast<size_t>(offset), length);
    const size_t n = std::min(size, length - from);
    std::memcpy(buffer, entry->content.data() + from, n);
    return static_cast<int>(n);
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <graph> <dir> [options of FUSE]\n", argv[0]);
        return 2;
    }
    try {
        MakeTree(tfvfs::LoadGraph(argv[1]));
    } catch (const std::exception& error) {
        // The messages of TensorFlow name the file.
        std::fprintf(stderr, "%s: %s\n", argv[0], error.what());
        return 1;
    }
    // FUSE gets the arguments without <graph>.
    std::vector<char*> args = {argv[0]};
    args.insert(args.end(), argv + 2, argv + argc);
    fuse_operations operations{};
    operations.getattr = GetAttr;
    operations.readlink = ReadLink;
    operations.read = Read;
    operations.readdir = ReadDir;
    return fuse_main(static_cast<int>(args.size()), args.data(), &operations, nullptr);
}
