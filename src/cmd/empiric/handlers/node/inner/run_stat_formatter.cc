#include "cmd/empiric/handlers/node/inner/run_stat_formatter.h"

#include "inner/probe/converter.h"
#include "inner/probe/mode.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::node {

    const char RunStatFormatter::kDefault[] = "numerics";

    const std::vector<::empiric::inner::probe::Mode>& RunStatFormatter::Modes() {
        static const std::vector<::empiric::inner::probe::Mode> modes = [] {
            std::vector<::empiric::inner::probe::Mode> all;
            for (const ::empiric::inner::probe::Mode& mode :
                 ::empiric::inner::probe::Mode::kModes) {
                if (mode.value != ::empiric::inner::probe::Mode::kNoTensor) {
                    all.push_back(mode);
                }
            }
            all.push_back(::empiric::inner::probe::Mode::kNumerics);

            return all;
        }();

        return modes;
    }

    std::string RunStatFormatter::Line(
        const std::string& name,
        const std::vector<::empiric::inner::probe::Field>& fields
    ) const {
        std::string line = name;
        for (const ::empiric::inner::probe::Field& field : fields) {
            line += "  ";
            line += field.name;
            line += ' ';
            line += Value(field.value);
        }

        return line;
    }

    std::string RunStatFormatter::Untaken(
        const std::string& name,
        TF_DataType type,
        const std::string& mode
    ) const {
        return name + "  type " +
            Value(tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type))) +
            "  no sum of " + mode;
    }

    std::string RunStatFormatter::Value(const std::string& value) const {
        const ::empiric::inner::text::Colorizer::Role role = value == "-"
            ? ::empiric::inner::text::Colorizer::Role::kNone
            : ::empiric::inner::text::Colorizer::Role::kValue;

        return colorizer_.Colorize(role, value);
    }

}
