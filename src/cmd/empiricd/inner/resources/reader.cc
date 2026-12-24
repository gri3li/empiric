#include "cmd/empiricd/inner/resources/reader.h"

#include <algorithm>
#include <vector>

#include "inner/tensor/tensor.h"

namespace empiric::cmd::empiricd::inner::resources {

    std::optional<std::string> Reader::Read(
        const std::string& target,
        const std::string& name,
        const tensorflow::NodeDef& declaration
    ) const {
        Action action(declaration);
        if (action.kind() == Action::Kind::kIterator) {
            throw Refused(declaration.name() + ": reading an iterator would move it");
        }
        TF_Operation* resource = action.Declare(name);

        return action.kind() == Action::Kind::kTable ? Table(action, target, resource)
                                                     : Variable(action, target, resource);
    }

    std::optional<std::string> Reader::Table(
        Action& action,
        const std::string& target,
        TF_Operation* table
    ) const {
        TF_Operation* exported = action.Add(
            "LookupTableExportV2",
            {{table, 0}},
            {{"Tkeys", action.Attr("key_dtype")}, {"Tvalues", action.Attr("value_dtype")}}
        );
        std::vector<Action::Tensor> tensors;
        try {
            tensors = action.Run(target, {{exported, 0}, {exported, 1}});
        } catch (const Action::NotReady&) {
            return std::nullopt;
        }
        const std::vector<std::string> keys = tensor_formatter_.Rows(tensors[0].get());
        const std::vector<std::string> values = tensor_formatter_.Rows(tensors[1].get());
        std::vector<std::string> lines;
        for (size_t i = 0; i < keys.size() && i < values.size(); ++i) {
            lines.push_back(keys[i] + "\t" + values[i] + "\n");
        }
        std::sort(lines.begin(), lines.end());
        std::string text;
        for (const std::string& line : lines) {
            text += line;
        }

        return text;
    }

    std::optional<std::string> Reader::Variable(
        Action& action,
        const std::string& target,
        TF_Operation* variable
    ) const {
        const tensorflow::AttrValue dtype = action.Attr("dtype");
        const bool handle = action.kind() == Action::Kind::kVariable;
        TF_Operation* initialized = handle
            ? action.Add("VarIsInitializedOp", {{variable, 0}}, {})
            : action.Add("IsVariableInitialized", {{variable, 0}}, {{"dtype", dtype}});
        TF_Operation* value = handle
            ? action.Add("ReadVariableOp", {{variable, 0}}, {{"dtype", dtype}})
            : action.Add("Identity", {{variable, 0}}, {{"T", dtype}});
        const std::vector<Action::Tensor> has = action.Run(target, {{initialized, 0}});
        if (!*static_cast<const bool*>(TF_TensorData(has[0].get()))) {
            return std::nullopt;
        }
        const std::vector<Action::Tensor> tensors = action.Run(target, {{value, 0}});

        return tensor_formatter_.Format(tensors[0].get());
    }

}
