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

}
