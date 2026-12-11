// A prototype: a graph as a read-only file system, a directory per node.
//
//   nodes/y/def          the whole node, as in the GraphDef
//   nodes/y/op           Mul
//   nodes/y/attrs/T      type: DT_FLOAT
//   nodes/y/inputs/0     -> ../../x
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

void MakeTree(const std::vector<tfvfs::Node>& nodes) {
    g_tree["/"] = {S_IFDIR | 0555, ""};
    g_tree["/nodes"] = {S_IFDIR | 0555, ""};
    for (const tfvfs::Node& node : nodes) {
        const std::string dir = "/nodes/" + node.name;
        // A scope is a directory: "dense/MatMul" is in "dense".
        size_t slash = 0;
        std::string up = "../../";
        while ((slash = node.name.find('/', slash)) != std::string::npos) {
            g_tree.emplace("/nodes/" + node.name.substr(0, slash), Entry{S_IFDIR | 0555, ""});
            up += "../";
            ++slash;
        }
        g_tree[dir] = {S_IFDIR | 0555, ""};
        g_tree[dir + "/attrs"] = {S_IFDIR | 0555, ""};
        g_tree[dir + "/inputs"] = {S_IFDIR | 0555, ""};
        g_tree[dir + "/def"] = {S_IFREG | 0444, node.definition};
        g_tree[dir + "/op"] = {S_IFREG | 0444, node.op + "\n"};
        for (const auto& [name, value] : node.attrs) {
            g_tree[dir + "/attrs/" + name] = {S_IFREG | 0444, value + "\n"};
        }
        // By the number of the input: a node may be an input twice. The link
        // goes to the node; the number of its output is in `def` only.
        for (size_t i = 0; i < node.inputs.size(); ++i) {
            g_tree[dir + "/inputs/" + std::to_string(i)] = {
                S_IFLNK | 0777, up + tfvfs::InputNode(node.inputs[i])};
        }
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
