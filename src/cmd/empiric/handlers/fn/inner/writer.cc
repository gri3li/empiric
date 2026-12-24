#include "cmd/empiric/handlers/fn/inner/writer.h"

#include <stdexcept>

#include "inner/definition/text_formatter.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::fn {

    std::string Writer::Text(const tensorflow::FunctionDef& function) const {
        tensorflow::FunctionDef file = function;
        file.clear_node_def();

        return text_formatter_.Message(file);
    }

    void Writer::Write(
        const std::filesystem::path& root,
        const tensorflow::FunctionDef& function
    ) const {
        const std::filesystem::path path = root /
            ::empiric::inner::layout::Location::FunctionPath(function.signature().name()) /
            ::empiric::inner::layout::Location::kFunctionFile;
        try {
            mount_writer_.Write(path, Text(function), false);
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(
                std::string(error.what()) +
                "; the graph changed after the check, see the log of empiricd (empiric mount show)"
            );
        }
    }

}
