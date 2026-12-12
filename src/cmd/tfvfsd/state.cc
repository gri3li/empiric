#include "state.h"

namespace tfvfs {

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
