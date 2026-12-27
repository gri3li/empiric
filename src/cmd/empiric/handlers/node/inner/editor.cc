#include "cmd/empiric/handlers/node/inner/editor.h"

#include <string>

namespace empiric::cmd::empiric::handlers::node {

    void Editor::ResolveBodyInputs(
        tensorflow::NodeDef& node,
        const inner::client::NodeFile& located,
        const tensorflow::GraphDef& graph
    ) const {
        if (located.location.function.empty()) {
            return;
        }
        for (std::string& input : *node.mutable_input()) {
            input = bodies_.Input(graph, located.location.function, input);
        }
    }

}
