#include "inner/definition/completer.h"

#include <charconv>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "inner/definition/input.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::definition {

    using google::protobuf::RepeatedPtrField;
    using tensorflow::AttrValue;
    using tensorflow::DataType;
    using tensorflow::FunctionDef;
    using tensorflow::FunctionLibraryDefinition;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;
    using tensorflow::OpDef;

    class Completer::Nodes {
      public:
        // `signature` is of the function whose body the nodes are; none for the
        // graph. What it takes must outlive it.
        Nodes(
            RepeatedPtrField<NodeDef>& nodes,
            const FunctionLibraryDefinition& ops,
            const OpDef* signature
        )
            : nodes_(nodes)
            , ops_(ops)
            , body_(signature != nullptr) {
            for (NodeDef& node : nodes_) {
                by_name_[node.name()] = &node;
            }
            if (signature) {
                for (const OpDef::ArgDef& arg : signature->input_arg()) {
                    arguments_[arg.name()] = arg.type();
                }
            }
        }

        void Complete() {
            std::map<std::string, std::vector<NodeDef*>> consumers;
            std::deque<NodeDef*> queue;
            for (NodeDef& node : nodes_) {
                queue.push_back(&node);
                for (const std::string& input : Data(node)) {
                    consumers[Input::Node(input)].push_back(&node);
                }
            }
            // It ends: a node comes back only after it got an attribute.
            while (!queue.empty()) {
                NodeDef* node = queue.front();
                queue.pop_front();
                if (!Fill(*node)) {
                    continue;
                }
                queue.push_back(node);
                for (NodeDef* consumer : consumers[node->name()]) {
                    queue.push_back(consumer);
                }
            }
        }

      private:
        const OpDef* Op(const NodeDef& node) const {
            const OpDef* def = nullptr;

            return ops_.LookUpOpDef(node.op(), &def).ok() ? def : nullptr;
        }

        // The inputs but the control ones.
        static std::vector<std::string> Data(const NodeDef& node) {
            std::vector<std::string> data;
            for (const std::string& input : node.input()) {
                if (!input.starts_with('^')) {
                    data.push_back(input);
                }
            }

            return data;
        }

        static std::optional<int> Number(const std::string& text) {
            int number = 0;
            const char* end = text.data() + text.size();
            const auto [rest, error] = std::from_chars(text.data(), end, number);
            if (error != std::errc() || rest != end || number < 0) {
                return std::nullopt;
            }

            return number;
        }

        // The attribute that sets the size of the list `arg`; "" for one tensor.
        static const std::string& SizeAttr(const OpDef::ArgDef& arg) {
            return arg.number_attr().empty() ? arg.type_list_attr() : arg.number_attr();
        }

        // The value of an attribute of `node`: its own, or the default of `def`, but
        // not of one that the inputs tell: it is not known yet.
        static const AttrValue* Value(
            const NodeDef& node,
            const OpDef& def,
            const std::string& name
        ) {
            const auto it = node.attr().find(name);
            if (it != node.attr().end()) {
                return &it->second;
            }
            for (const OpDef::ArgDef& arg : def.input_arg()) {
                if (arg.type_attr() == name || SizeAttr(arg) == name) {
                    return nullptr;
                }
            }
            for (const OpDef::AttrDef& attr : def.attr()) {
                if (attr.name() == name && attr.has_default_value()) {
                    return &attr.default_value();
                }
            }

            return nullptr;
        }

        // How many tensors `arg` of a node is; none if it is not known.
        static std::optional<int> Size(
            const NodeDef& node,
            const OpDef& def,
            const OpDef::ArgDef& arg
        ) {
            if (SizeAttr(arg).empty()) {
                return 1;
            }
            const AttrValue* value = Value(node, def, SizeAttr(arg));
            if (!value) {
                return std::nullopt;
            }

            return arg.number_attr().empty() ? value->list().type_size()
                                             : static_cast<int>(value->i());
        }

        // The type of the output `index` of `arg` of `node`.
        static DataType TypeOf(
            const NodeDef& node,
            const OpDef& def,
            const OpDef::ArgDef& arg,
            int index
        ) {
            DataType type = arg.type();
            if (!arg.type_attr().empty()) {
                const AttrValue* value = Value(node, def, arg.type_attr());
                type = value ? value->type() : tensorflow::DT_INVALID;
            } else if (!arg.type_list_attr().empty()) {
                const AttrValue* value = Value(node, def, arg.type_list_attr());
                type = value && index < value->list().type_size() ? value->list().type(index)
                                                                  : tensorflow::DT_INVALID;
            }

            // A reference, of a VariableV2, is of its type.
            return tensorflow::IsRefType(type) ? tensorflow::RemoveRefType(type) : type;
        }

        // The type of an input; DT_INVALID when it is not known.
        DataType InputType(const std::string& input) const {
            if (const auto it = arguments_.find(input); it != arguments_.end()) {
                return it->second;
            }
            const auto it = by_name_.find(Input::Node(input));
            const OpDef* def = it == by_name_.end() ? nullptr : Op(*it->second);
            if (!def) {
                return tensorflow::DT_INVALID;
            }
            const NodeDef& node = *it->second;
            const size_t colon = input.find(':');
            // In a body mul:z:0 is an output by the name of its arg, in the graph
            // mul:1 is by its number among all.
            const size_t last = body_ ? input.rfind(':') : colon;
            if (body_ && (colon == std::string::npos || last == colon)) {
                return tensorflow::DT_INVALID;
            }
            const std::optional<int> number = colon == std::string::npos
                ? 0
                : Number(input.substr(last + 1));
            if (!number) {
                return tensorflow::DT_INVALID;
            }
            const std::string name = body_ ? input.substr(colon + 1, last - colon - 1) : "";
            int first = 0;
            for (const OpDef::ArgDef& arg : def->output_arg()) {
                if (body_) {
                    if (arg.name() == name) {
                        return TypeOf(node, *def, arg, *number);
                    }
                    continue;
                }
                const std::optional<int> size = Size(node, *def, arg);
                if (!size) {
                    return tensorflow::DT_INVALID;
                }
                if (*number < first + *size) {
                    return TypeOf(node, *def, arg, *number - first);
                }
                first += *size;
            }

            return tensorflow::DT_INVALID;
        }

        // The count of the inputs of each arg of `def`: the one list of no size has
        // what the others leave. None if that cannot be told.
        static std::vector<int> Sizes(const NodeDef& node, const OpDef& def, int inputs) {
            std::vector<int> sizes;
            int known = 0;
            std::optional<size_t> unknown;
            for (const OpDef::ArgDef& arg : def.input_arg()) {
                const std::optional<int> size = Size(node, def, arg);
                // Two of no size, or a size written that cannot be.
                if ((!size && unknown) || size.value_or(0) < 0 || size.value_or(0) > inputs) {
                    return {};
                }
                if (!size) {
                    unknown = sizes.size();
                }
                sizes.push_back(size.value_or(0));
                known += sizes.back();
            }
            if (unknown && inputs >= known) {
                sizes[*unknown] = inputs - known;
                known = inputs;
            }

            return known == inputs ? sizes : std::vector<int>();
        }

        // Fills in what is known of `node`; whether that was something.
        bool Fill(NodeDef& node) const {
            const OpDef* def = Op(node);
            if (!def) {
                return false;
            }
            const std::vector<std::string> data = Data(node);
            const std::vector<int> sizes = Sizes(node, *def, static_cast<int>(data.size()));
            auto& attrs = *node.mutable_attr();
            bool filled = false;
            size_t next = 0;
            for (size_t a = 0; a < sizes.size(); ++a) {
                const OpDef::ArgDef& arg = def->input_arg(static_cast<int>(a));
                std::vector<DataType> types;
                const bool wanted = (!arg.type_attr().empty() &&
                                     !attrs.contains(arg.type_attr())) ||
                    (!arg.type_list_attr().empty() && !attrs.contains(arg.type_list_attr()));
                for (int i = 0; i < sizes[a]; ++i, ++next) {
                    if (wanted) {
                        types.push_back(InputType(data[next]));
                    }
                }
                if (!arg.number_attr().empty() && !attrs.contains(arg.number_attr())) {
                    attrs[arg.number_attr()].set_i(sizes[a]);
                    filled = true;
                }
                if (!wanted) {
                    continue;
                }
                if (!arg.type_attr().empty()) {
                    for (const DataType type : types) {
                        if (type != tensorflow::DT_INVALID) {
                            attrs[arg.type_attr()].set_type(type);
                            filled = true;
                            break;
                        }
                    }
                    continue;
                }
                AttrValue list;
                list.mutable_list(); // a list, of no types too
                bool known = true;
                for (const DataType type : types) {
                    known = known && type != tensorflow::DT_INVALID;
                    list.mutable_list()->add_type(type);
                }
                if (known) {
                    attrs[arg.type_list_attr()] = list;
                    filled = true;
                }
            }

            return filled;
        }

        RepeatedPtrField<NodeDef>& nodes_;
        const FunctionLibraryDefinition& ops_;
        const bool body_;
        std::map<std::string, NodeDef*> by_name_;
        std::map<std::string, DataType> arguments_;
    };

    void Completer::Complete(GraphDef& def) const {
        // The functions are ops too, by their signatures.
        const FunctionLibraryDefinition ops(tensorflow::OpRegistry::Global(), def.library());
        Nodes(*def.mutable_node(), ops, nullptr).Complete();
        // Not mutable_library() of a graph with none: it would make one.
        if (!def.has_library()) {
            return;
        }
        for (FunctionDef& function : *def.mutable_library()->mutable_function()) {
            const OpDef signature = function.signature();
            Nodes(*function.mutable_node_def(), ops, &signature).Complete();
        }
    }

}
