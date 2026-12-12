#include "state.h"

#include <stdexcept>

#include "tsl/platform/env.h"

namespace tfvfs {

void Load(State& state, const std::string& path) {
    const bool text = path.size() >= 6 && path.compare(path.size() - 6, 6, ".pbtxt") == 0;
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = text ? tsl::ReadTextProto(env, path, &state.def)
                                     : tsl::ReadBinaryProto(env, path, &state.def);
    if (!status.ok()) {
        throw std::runtime_error(std::string(status.message()));
    }
    Reindex(state);
}

void Reindex(State& state) {
    state.nodes.clear();
    for (const tensorflow::NodeDef& node : state.def.node()) {
        state.nodes[node.name()] = &node;
    }
    state.functions.clear();
    for (const tensorflow::FunctionDef& function : state.def.library().function()) {
        FunctionIndex& index = state.functions[function.signature().name()];
        index.def = &function;
        for (const tensorflow::NodeDef& node : function.node_def()) {
            index.nodes[node.name()] = &node;
        }
    }
}

} // namespace tfvfs
