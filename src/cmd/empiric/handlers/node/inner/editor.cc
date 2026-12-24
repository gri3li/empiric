#include "cmd/empiric/handlers/node/inner/editor.h"

#include "inner/definition/text_formatter.h"

namespace empiric::cmd::empiric::handlers::node {

    void Editor::SetComment(
        tensorflow::NodeDef& node,
        const std::vector<std::string>& lines
    ) const {
        std::string text = lines.front();
        for (size_t i = 1; i < lines.size(); ++i) {
            text += "\n" + lines[i];
        }
        (*node.mutable_attr())[::empiric::inner::definition::TextFormatter::kComment].set_s(text);
    }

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
