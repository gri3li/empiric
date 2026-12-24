#include "cmd/empiric/handlers/op/inner/example_builder.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

#include "cmd/empiric/inner/attr/op_def_reader.h"

namespace empiric::cmd::empiric::handlers::op {

    std::string ExampleBuilder::Build(const tensorflow::OpDef& def) const {
        std::string name = def.name();
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        std::string text = "empiric node mk nodes/" + name + ".pbtxt " + def.name();
        for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
            text += " --input " + arg.name();
            if (!arg.number_attr().empty() || !arg.type_list_attr().empty()) {
                text += " --input ...";
            }
        }
        const std::vector<std::string> inferred = inner::attr::OpDefReader::Inferred(def);
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            if (!attr.has_default_value() &&
                std::find(inferred.begin(), inferred.end(), attr.name()) == inferred.end()) {
                text += " --attr " + attr.name() + "=<" + attr.type() + ">";
            }
        }

        return text;
    }

}
