#include "definition/definition.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

#include "inner/definition/resource.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/layout/location.h"
#include "tsl/platform/env.h"

namespace empiric::definition {
namespace {

bool IsText(const std::string& path) {
    return path.ends_with(".pbtxt");
}

} // namespace

void Load(Graph& graph, const std::string& path) {
    tsl::Env* env = tsl::Env::Default();
    if (IsText(path)) {
        // As graph.pbtxt: the comments of the nodes are lines of #.
        std::string text;
        const absl::Status status = tsl::ReadFileToString(env, path, &text);
        if (!status.ok()) {
            throw std::runtime_error(std::string(status.message()));
        }
        try {
            graph.def = inner::definition::TextParser().Graph(text);
        } catch (const std::invalid_argument& error) {
            throw std::runtime_error(path + ":" + error.what());
        }
    } else {
        // A SavedModel, saved_model.pb, is refused here too.
        const absl::Status status = tsl::ReadBinaryProto(env, path, &graph.def);
        if (!status.ok()) {
            throw std::runtime_error(
                path + ": not a GraphDef in the binary format: " + std::string(status.message())
            );
        }
    }
    struct stat st{};
    if (::stat(path.c_str(), &st) == 0) {
        graph.loaded = static_cast<int64_t>(st.st_mtim.tv_sec) * 1'000'000'000 + st.st_mtim.tv_nsec;
    }
    graph.changed = graph.loaded;
    Reindex(graph);
}

void Reindex(Graph& graph) {
    graph.nodes.clear();
    for (const tensorflow::NodeDef& node : graph.def.node()) {
        graph.nodes[node.name()] = &node;
    }
    graph.functions.clear();
    for (const tensorflow::FunctionDef& function : graph.def.library().function()) {
        FunctionIndex& index = graph.functions[function.signature().name()];
        index.def = &function;
        for (const tensorflow::NodeDef& node : function.node_def()) {
            index.nodes[node.name()] = &node;
        }
    }
    // The first node wins when two declare one resource.
    graph.declarations.clear();
    for (const tensorflow::NodeDef& node : graph.def.node()) {
        if (const std::optional<std::string> name = inner::definition::Resource::Name(node)) {
            graph.declarations.emplace(*name, &node);
        }
    }
}

tensorflow::GraphDef Persistent(const tensorflow::GraphDef& def) {
    tensorflow::GraphDef kept = def;
    kept.clear_node();
    for (const tensorflow::NodeDef& node : def.node()) {
        if (!inner::layout::Location::IsTemporary(node.name())) {
            *kept.add_node() = node;
        }
    }
    return kept;
}

void Save(const tensorflow::GraphDef& def, const std::string& path) {
    const std::string temporary = path + ".tmp-" + std::to_string(getpid());
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = IsText(path)
        ? tsl::WriteStringToFile(
              env,
              temporary,
              inner::definition::TextFormatter().Graph(def, true)
          )
        : tsl::WriteBinaryProto(env, temporary, def);
    if (!status.ok()) {
        std::remove(temporary.c_str());
        throw std::runtime_error(std::string(status.message()));
    }
    if (std::rename(temporary.c_str(), path.c_str()) != 0) {
        const std::string error = std::strerror(errno);
        std::remove(temporary.c_str());
        throw std::runtime_error(path + ": " + error);
    }
}

bool IsScope(const NodeIndex& nodes, const std::string& name) {
    if (name.empty()) {
        return true;
    }
    const std::string prefix = name + "/";
    const auto it = nodes.lower_bound(prefix);
    return it != nodes.end() && it->first.starts_with(prefix);
}

} // namespace empiric::definition
