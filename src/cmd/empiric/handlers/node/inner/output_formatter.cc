#include "cmd/empiric/handlers/node/inner/output_formatter.h"

#include <stdexcept>

#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::node {

    std::string OutputFormatter::Type(const tensorflow::NodeDef& node) const {
        auto it = defs_.find(node.op());
        if (it == defs_.end()) {
            std::optional<tensorflow::OpDef> def;
            try {
                def = registry_.Get(node.op());
            } catch (const std::runtime_error&) {
                def.reset(); // a function called as an op: its outputs are not told
            }
            it = defs_.emplace(node.op(), def).first;
        }
        if (!it->second || it->second->output_arg().empty()) {
            return "";
        }
        const tensorflow::OpDef::ArgDef& arg = it->second->output_arg(0);
        if (arg.type() != tensorflow::DT_INVALID) {
            return tensorflow::DataTypeString(arg.type());
        }
        const std::string& name = arg.type_attr().empty() ? arg.type_list_attr() : arg.type_attr();
        const auto value = node.attr().find(name);
        if (value == node.attr().end()) {
            return "";
        }
        if (value->second.value_case() == tensorflow::AttrValue::kType) {
            return tensorflow::DataTypeString(value->second.type());
        }
        if (value->second.has_list() && value->second.list().type_size() > 0) {
            return tensorflow::DataTypeString(value->second.list().type(0));
        }

        return "";
    }

    std::string OutputFormatter::Shape(const tensorflow::NodeDef& node) const {
        // A handle, as of VarHandleOp, is a scalar: its `shape` is of the value.
        const std::string type = Type(node);
        const auto it = node.attr().find("shape");
        if (type.empty() || type == "resource" || it == node.attr().end() ||
            !it->second.has_shape()) {
            return "";
        }
        if (it->second.shape().unknown_rank()) {
            return "?";
        }
        std::string text = "[";
        for (const tensorflow::TensorShapeProto::Dim& dim : it->second.shape().dim()) {
            text += (text.size() > 1 ? " " : "") +
                (dim.size() < 0 ? std::string("?") : std::to_string(dim.size()));
        }

        return text + "]";
    }

}
