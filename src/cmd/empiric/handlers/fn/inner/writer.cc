#include "cmd/empiric/handlers/fn/inner/writer.h"

#include <stdexcept>

#include "client/client.h"
#include "definition/text.h"
#include "layout/layout.h"

namespace empiric::cmd::empiric::handlers::fn {

std::string Writer::Text(const tensorflow::FunctionDef& function) const {
    tensorflow::FunctionDef file = function;
    file.clear_node_def();
    return definition::MessageText(file);
}

void Writer::Write(
    const std::filesystem::path& root,
    const tensorflow::FunctionDef& function
) const {
    const std::filesystem::path path =
        root / layout::FunctionPath(function.signature().name()) / layout::kFunctionFile;
    try {
        client::WriteNode(path, Text(function), false);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(
            std::string(error.what()) +
            "; the graph changed after the check, see the log of empiricd (empiric mount show)"
        );
    }
}

} // namespace empiric::cmd::empiric::handlers::fn
