#include "cmd/empiric/inner/attr/op_def_reader.h"

namespace empiric::cmd::empiric::inner::attr {

    tensorflow::OpDef OpDefReader::Read(
        const std::string& op,
        const tensorflow::GraphDef& graph
    ) const {
        for (const tensorflow::FunctionDef& function : graph.library().function()) {
            if (function.signature().name() == op) {
                return function.signature();
            }
        }

        return registry_.Get(op);
    }

    std::vector<std::string> OpDefReader::Inferred(const tensorflow::OpDef& def) {
        std::vector<std::string> names;
        for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
            for (const std::string& name :
                 {arg.type_attr(), arg.number_attr(), arg.type_list_attr()}) {
                if (!name.empty()) {
                    names.push_back(name);
                }
            }
        }

        return names;
    }

}
