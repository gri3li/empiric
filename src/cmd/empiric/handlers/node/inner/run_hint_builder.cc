#include "cmd/empiric/handlers/node/inner/run_hint_builder.h"

#include "inner/definition/input.h"
#include "inner/definition/resource.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::node {

    std::string RunHintBuilder::Build(
        const std::string& message,
        const tensorflow::GraphDef& def,
        const std::vector<std::string>& starts,
        const std::set<std::string>& fed
    ) const {
        const std::string placeholder = Quoted(message, "placeholder tensor '");
        if (!placeholder.empty()) {
            std::string inputs;
            bool named = false;
            for (const tensorflow::NodeDef* node : feeds_.Build(def, starts, fed)) {
                inputs += (inputs.empty() ? "" : " ") + InputOf(*node);
                named = named || node->name() == placeholder;
            }
            if (!named) {
                // Not found by the inputs, as a node of a function: by its name.
                for (const tensorflow::NodeDef& node : def.node()) {
                    if (node.name() == placeholder) {
                        inputs += (inputs.empty() ? "" : " ") + InputOf(node);
                    }
                }
            }

            return "hint: " + (inputs.empty() ? "--input " + placeholder + "=..." : inputs);
        }
        std::string variable = Word(message, "uninitialized value ");
        if (variable.empty()) {
            variable = Word(message, "Could not find variable ");
        }
        if (variable.empty()) {
            return "";
        }
        // The nodes that declare it: its name, or its shared_name.
        std::vector<std::string> declared;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (node.name() == variable ||
                ::empiric::inner::definition::Resource::Name(node) == variable) {
                declared.push_back(node.name());
            }
        }
        for (const tensorflow::NodeDef& node : def.node()) {
            const bool sets = node.op() == "Assign" || node.op() == "AssignVariableOp";
            if (!sets || node.input_size() == 0) {
                continue;
            }
            for (const std::string& name : declared) {
                if (::empiric::inner::definition::Input::Node(node.input(0)) == name) {
                    return "hint: " + variable + " has no value yet: run " +
                        ::empiric::inner::layout::Location::NodePath("", node.name()) +
                        " first, it sets it";
                }
            }
        }

        return "hint: " + variable +
            " has no value yet: run a node that sets it, such as an Assign";
    }

    std::string RunHintBuilder::InputOf(const tensorflow::NodeDef& node) const {
        const std::string type = outputs_.Type(node);
        const std::string shape = outputs_.Shape(node);

        return "--input " + node.name() + "=<" + (type.empty() ? "?" : type) +
            (shape.empty() || shape == "?" ? "" : " " + shape) + ">";
    }

    std::string RunHintBuilder::Quoted(const std::string& message, const std::string& before) {
        const size_t at = message.find(before);
        if (at == std::string::npos) {
            return "";
        }
        const size_t open = at + before.size();
        const size_t close = message.find('\'', open);

        return close == std::string::npos ? "" : message.substr(open, close - open);
    }

    std::string RunHintBuilder::Word(const std::string& message, const std::string& before) {
        const size_t at = message.find(before);
        if (at == std::string::npos) {
            return "";
        }
        const size_t start = at + before.size();
        std::string word = message.substr(start, message.find_first_of(" \n", start) - start);
        while (!word.empty() && (word.back() == '.' || word.back() == ',')) {
            word.pop_back();
        }

        return word;
    }

}
