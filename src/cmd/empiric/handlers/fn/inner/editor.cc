#include "cmd/empiric/handlers/fn/inner/editor.h"

#include <CLI/CLI.hpp>
#include <cctype>
#include <stdexcept>

#include "cmd/empiric/inner/graph/problem.h"
#include "inner/definition/edit_error.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::fn {

    tensorflow::OpDef::ArgDef Editor::ParseArg(
        const std::string& option,
        const std::string& text
    ) const {
        const size_t colon = text.find(':');
        if (colon == std::string::npos || colon == 0) {
            throw CLI::ValidationError(option, text + ": not name:type, such as x:float");
        }
        const std::string type_text = text.substr(colon + 1);
        tensorflow::DataType type = tensorflow::DT_INVALID;
        std::string upper = "DT_";
        for (const char c : type_text) {
            upper += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        if (!tensorflow::DataType_Parse(type_text, &type) &&
            !tensorflow::DataType_Parse(upper, &type)) {
            throw CLI::ValidationError(option, text + ": no type " + type_text + ", such as float");
        }
        tensorflow::OpDef::ArgDef arg;
        arg.set_name(text.substr(0, colon));
        arg.set_type(type);

        return arg;
    }

    void Editor::SetRet(
        tensorflow::FunctionDef& function,
        const tensorflow::GraphDef& graph,
        const std::vector<std::string>& pairs
    ) const {
        for (const std::string& pair : pairs) {
            const size_t eq = pair.find('=');
            if (eq == std::string::npos) {
                throw CLI::ValidationError("--ret", pair + ": not output=input, such as y=mul");
            }
            const std::string output = pair.substr(0, eq);
            bool found = false;
            for (const auto& arg : function.signature().output_arg()) {
                found = found || arg.name() == output;
            }
            if (!found) {
                std::string message = pair;
                message += ": no output " + output;
                throw CLI::ValidationError("--ret", message);
            }
            auto& ret = *function.mutable_ret();
            ret[output] = bodies_.Input(graph, function.signature().name(), pair.substr(eq + 1));
        }
    }

    void Editor::Check(
        const tensorflow::GraphDef& def,
        const std::string& name,
        const std::function<void(tensorflow::GraphDef&)>& edit,
        bool dry_run
    ) const {
        tensorflow::GraphDef next = def;
        try {
            edit(next);
        } catch (const ::empiric::inner::definition::EditError& error) {
            throw std::runtime_error(error.what());
        }
        std::string broken;
        for (const inner::graph::Problem& problem : edits_.Check(def, next, name, "")) {
            broken += (broken.empty() ? "" : "\n") + problem.Text();
        }
        if (broken.empty()) {
            return;
        }
        if (!dry_run) {
            throw std::runtime_error(broken);
        }
        logger_.Note(broken);
    }

}
