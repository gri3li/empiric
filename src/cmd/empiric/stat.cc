#include "stat.h"

#include "style/style.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::stat {
namespace {

std::string Value(const std::string& value) {
    const style::Role role = value == "-" ? style::Role::kNone : style::Role::kValue;
    return style::Paint(style::Stream::kOut, role, value);
}

} // namespace

const char kDefault[] = "numerics";

const std::vector<probe::Mode>& Modes() {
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

std::string Line(const std::string& name, const std::vector<probe::Field>& fields) {
    std::string line = name;
    for (const probe::Field& field : fields) {
        line += "  ";
        line += field.name;
        line += " ";
        line += Value(field.value);
    }
    return line;
}

std::string Untaken(const std::string& name, TF_DataType type, const std::string& mode) {
    return name + "  type " +
        Value(tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type))) +
        "  no sum of " + mode;
}

} // namespace empiric::stat
