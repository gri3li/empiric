#include "cmd/empiric/handlers/node/inner/area_extractor.h"

#include <stdexcept>

#include "inner/definition/input.h"

namespace empiric::cmd::empiric::handlers::node {

    tensorflow::GraphDef AreaExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::string& function
    ) const {
        if (function.empty()) {
            return def;
        }
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            if (f.signature().name() != function) {
                continue;
            }
            tensorflow::GraphDef area;
            for (const tensorflow::NodeDef& node : f.node_def()) {
                tensorflow::NodeDef* copy = area.add_node();
                *copy = node;
                copy->clear_input();
                for (const std::string& input : node.input()) {
                    if (!::empiric::inner::definition::Input::IsArgument(input)) {
                        copy->add_input(input);
                    }
                }
            }

            return area;
        }
        throw std::runtime_error("no function " + function);
    }

}
