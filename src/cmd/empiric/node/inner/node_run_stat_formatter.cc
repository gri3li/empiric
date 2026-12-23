#include "cmd/empiric/node/inner/node_run_stat_formatter.h"

#include "tensorflow/core/framework/types.h"

namespace empiric {

const char NodeRunStatFormatter::kDefault[] = "numerics";

const std::vector<probe::Mode>& NodeRunStatFormatter::Modes() {
    static const std::vector<probe::Mode> modes = [] {
        std::vector<probe::Mode> all;
        for (const probe::Mode& mode : probe::kModes) {
            if (mode.value != probe::kNoTensor) {
                all.push_back(mode);
            }
        }
        all.push_back(probe::kNumerics);
        return all;
    }();
    return modes;
}

std::string
NodeRunStatFormatter::Line(const std::string& name, const std::vector<probe::Field>& fields) const {
    std::string line = name;
    for (const probe::Field& field : fields) {
        line += "  ";
        line += field.name;
        line += " ";
        line += Value(field.value);
    }
    return line;
}

std::string NodeRunStatFormatter::Untaken(
    const std::string& name,
    TF_DataType type,
    const std::string& mode
) const {
    return name + "  type " +
        Value(tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type))) +
        "  no sum of " + mode;
}

std::string NodeRunStatFormatter::Value(const std::string& value) const {
    const TextColorizer::Role role =
        value == "-" ? TextColorizer::Role::kNone : TextColorizer::Role::kValue;
    return colorizer_.Colorize(role, value);
}

} // namespace empiric
