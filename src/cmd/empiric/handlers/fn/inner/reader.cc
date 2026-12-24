#include "cmd/empiric/handlers/fn/inner/reader.h"

#include <stdexcept>

#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::fn {

    const tensorflow::FunctionDef* Reader::Find(
        const tensorflow::GraphDef& def,
        const std::string& name
    ) const {
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            if (function.signature().name() == name) {
                return &function;
            }
        }

        return nullptr;
    }

    const tensorflow::FunctionDef& Reader::Get(
        const tensorflow::GraphDef& def,
        const std::string& name,
        const std::string& given
    ) const {
        const tensorflow::FunctionDef* function = Find(def, name);
        if (!function) {
            throw std::runtime_error(given + ": no function " + name + "; empiric fn mk makes it");
        }

        return *function;
    }

    std::string Reader::CallerFile(
        const std::filesystem::path& root,
        const std::string& caller,
        bool relative
    ) const {
        if (caller.starts_with("gradient of ")) {
            return "";
        }
        const size_t colon = caller.find(':');
        const std::string function = colon == std::string::npos ? "" : caller.substr(0, colon);
        const std::string node = colon == std::string::npos ? caller : caller.substr(colon + 1);

        return paths_.Format(
            root / ::empiric::inner::layout::Location::NodePath(function, node),
            relative
        );
    }

}
