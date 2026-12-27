#include "inner/definition/node_checker.h"

#include <algorithm>
#include <cctype>
#include <set>

#include "google/protobuf/descriptor.h"
#include "inner/tf/status.h"
#include "tensorflow/core/framework/attr_value_util.h"
#include "tensorflow/core/framework/op_def_util.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::definition {

    using tensorflow::NodeDef;
    using tensorflow::OpDef;

    std::vector<std::string> NodeChecker::Check(
        const NodeDef& node,
        const tensorflow::OpRegistryInterface& ops,
        bool body
    ) const {
        std::vector<std::string> wrong;
        const OpDef* op = nullptr;
        if (!ops.LookUpOpDef(node.op(), &op).ok()) {
            wrong.push_back("no op or function " + node.op());

            return wrong;
        }
        for (const std::string& input : node.input()) {
            if (!body && !IsInput(input)) {
                wrong.push_back("a bad input " + input);
            }
        }
        // In a function with attributes of its own an attribute may be one of them.
        for (const auto& [key, value] : node.attr()) {
            if (tensorflow::HasPlaceHolder(value)) {
                return wrong;
            }
        }
        CheckAttributes(node, *op, wrong);
        CheckCount(node, *op, wrong);

        return wrong;
    }

    void NodeChecker::CheckAttributes(
        const NodeDef& node,
        const OpDef& op,
        std::vector<std::string>& wrong
    ) {
        std::set<std::string> told; // by the inputs
        for (const OpDef::ArgDef& arg : op.input_arg()) {
            told.insert({arg.type_attr(), arg.number_attr(), arg.type_list_attr()});
        }
        std::set<std::string> names;
        for (const OpDef::AttrDef& attr : op.attr()) {
            names.insert(attr.name());
            const auto it = node.attr().find(attr.name());
            if (it != node.attr().end()) {
                const absl::Status status = tensorflow::ValidateAttrValue(it->second, attr);
                if (!status.ok()) {
                    wrong.push_back(tf::Status::Clean(std::string(status.message())));
                } else if (it->second.has_tensor()) {
                    CheckTensor(attr.name(), it->second.tensor(), wrong);
                }
            } else if (!attr.has_default_value() && !told.contains(attr.name())) {
                wrong.push_back(node.op() + " needs the attribute " + attr.name());
            }
        }
        const auto dtype = node.attr().find("dtype");
        const auto constant = node.attr().find("value");
        if (node.op() == "Const" && dtype != node.attr().end() && constant != node.attr().end() &&
            dtype->second.type() != constant->second.tensor().dtype()) {
            wrong.push_back(
                "dtype is " + tensorflow::DataTypeString(dtype->second.type()) + ", the value is " +
                tensorflow::DataTypeString(constant->second.tensor().dtype())
            );
        }
        for (const auto& [key, value] : node.attr()) {
            // One that TensorFlow does not check, such as its own _output_shapes.
            if (!key.starts_with('_') && !names.contains(key)) {
                wrong.push_back(node.op() + " has no attribute " + key);
            }
        }
    }

    void NodeChecker::CheckTensor(
        const std::string& name,
        const tensorflow::TensorProto& tensor,
        std::vector<std::string>& wrong
    ) {
        const std::string field = ValueField(tensor.dtype());
        if (field.empty()) {
            return;
        }
        const std::string type = tensorflow::DataTypeString(tensor.dtype());
        if (!tensor.tensor_content().empty()) {
            int64_t size = tensorflow::DataTypeSize(tensor.dtype()); // 0 for a string
            for (const auto& dim : tensor.tensor_shape().dim()) {
                size *= dim.size();
            }
            if (size > 0 && static_cast<uint64_t>(size) != tensor.tensor_content().size()) {
                wrong.push_back(
                    name + ": a tensor of " + type + " and of its shape has " +
                    std::to_string(size) + " bytes, this one " +
                    std::to_string(tensor.tensor_content().size())
                );
            }

            return;
        }
        std::vector<const google::protobuf::FieldDescriptor*> fields;
        tensor.GetReflection()->ListFields(tensor, &fields);
        std::string other;
        for (const google::protobuf::FieldDescriptor* each : fields) {
            const std::string found(each->name());
            if (found == field) {
                return;
            }
            if (found.ends_with("_val")) {
                other = found;
            }
        }
        if (!other.empty()) {
            std::string message = name + ": a tensor of " + type;
            message.append(" has its values in ").append(field);
            message.append(", these are in ").append(other).append(" and read as 0");
            message.append("; empiric node ch --attr dtype=").append(type).append(" converts them");
            wrong.push_back(message);
        }
    }

    std::string NodeChecker::ValueField(tensorflow::DataType type) {
        switch (type) {
            case tensorflow::DT_HALF:
            case tensorflow::DT_BFLOAT16:
                return "half_val";
            case tensorflow::DT_FLOAT:
                return "float_val";
            case tensorflow::DT_DOUBLE:
                return "double_val";
            case tensorflow::DT_INT8:
            case tensorflow::DT_UINT8:
            case tensorflow::DT_INT16:
            case tensorflow::DT_UINT16:
            case tensorflow::DT_INT32:
                return "int_val";
            case tensorflow::DT_UINT32:
                return "uint32_val";
            case tensorflow::DT_INT64:
                return "int64_val";
            case tensorflow::DT_UINT64:
                return "uint64_val";
            case tensorflow::DT_BOOL:
                return "bool_val";
            case tensorflow::DT_COMPLEX64:
                return "scomplex_val";
            case tensorflow::DT_COMPLEX128:
                return "dcomplex_val";
            case tensorflow::DT_STRING:
                return "string_val";
            default:
                return "";
        }
    }

    void NodeChecker::CheckCount(
        const NodeDef& node,
        const OpDef& op,
        std::vector<std::string>& wrong
    ) {
        const auto count = std::count_if(
            node.input().begin(),
            node.input().end(),
            [](const std::string& input) { return !input.starts_with('^'); }
        );
        int known = 0;
        bool open = false; // a list whose size the inputs tell
        for (const OpDef::ArgDef& arg : op.input_arg()) {
            const std::optional<int> size = Size(node, arg);
            open = open || !size;
            known += size.value_or(0);
        }
        if (count == known || (open && count > known)) {
            return;
        }
        wrong.push_back(
            node.op() + " takes " + (open ? "at least " : "") + std::to_string(known) +
            " inputs, the node has " + std::to_string(count)
        );
    }

    std::optional<int> NodeChecker::Size(const NodeDef& node, const OpDef::ArgDef& arg) {
        const std::string& name = arg.number_attr().empty() ? arg.type_list_attr()
                                                            : arg.number_attr();
        if (name.empty()) {
            return 1;
        }
        const auto it = node.attr().find(name);
        if (it == node.attr().end()) {
            return std::nullopt;
        }

        return arg.number_attr().empty() ? it->second.list().type_size()
                                         : static_cast<int>(it->second.i());
    }

    bool NodeChecker::IsInput(const std::string& input) {
        const size_t colon = input.find(':');
        if (input.starts_with('^') || colon == std::string::npos) {
            return colon == std::string::npos;
        }

        return colon + 1 < input.size() &&
            std::all_of(
                   input.begin() + static_cast<std::ptrdiff_t>(colon) + 1,
                   input.end(),
                   [](char c) { return std::isdigit(static_cast<unsigned char>(c)); }
            );
    }

}
