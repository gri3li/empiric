#include "tree.h"

#include <string>
#include <vector>

namespace tfvfs {

std::map<std::string, Entry> g_tree;

namespace {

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
    const std::vector<Node>& nodes,
    const std::string& root,
    bool in_function
) {
    for (const Node& node : nodes) {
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
                in_function && IsArgument(input) ? up + "../args/" + input
                                                 : up + InputNode(input));
        }
        if (!node.calls.empty()) {
            AddDir(path + "/calls");
            for (const auto& [by, function] : node.calls) {
                AddLink(path + "/calls/" + by, up + root + "functions/" + function);
            }
        }
    }
}

} // namespace

void MakeTree(const Graph& graph) {
    AddDir("/");
    AddDir("/nodes");
    AddDir("/functions");
    AddNodes("/nodes", graph.nodes, "../", false);
    for (const Function& function : graph.functions) {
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
                IsArgument(source) ? "../args/" + source : "../nodes/" + InputNode(source));
        }
        AddNodes(path + "/nodes", function.nodes, "../../../", true);
    }
}

const Entry* Find(const char* path) {
    const auto it = g_tree.find(path);
    return it != g_tree.end() ? &it->second : nullptr;
}

} // namespace tfvfs
