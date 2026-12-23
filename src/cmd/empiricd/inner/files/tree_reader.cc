#include "cmd/empiricd/inner/files/tree_reader.h"

namespace empiric::cmd::empiricd::inner::files {

std::optional<tree::Entry> TreeReader::Find(const char* path, bool list) const {
    return definition_.Read([&](const definition::Graph& graph) {
        return tree::Resolve(graph, info_, path, list);
    });
}

std::optional<tensorflow::NodeDef> TreeReader::Declaration(const std::string& name) const {
    return definition_.Read(
        [&](const definition::Graph& graph) -> std::optional<tensorflow::NodeDef> {
            const auto it = graph.declarations.find(name);
            if (it == graph.declarations.end()) {
                return std::nullopt;
            }
            return *it->second;
        }
    );
}

} // namespace empiric::cmd::empiricd::inner::files
