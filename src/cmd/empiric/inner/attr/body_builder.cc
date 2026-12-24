#include "cmd/empiric/inner/attr/body_builder.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace empiric::cmd::empiric::inner::attr {

    std::string BodyBuilder::Input(
        const tensorflow::GraphDef& graph,
        const std::string& function,
        const std::string& input
    ) const {
        const tensorflow::FunctionDef* body = nullptr;
        for (const tensorflow::FunctionDef& f : graph.library().function()) {
            if (f.signature().name() == function) {
                body = &f;
            }
        }
        if (!body || input.starts_with('^')) {
            return input;
        }
        const size_t colon = input.find(':');
        const std::string name = input.substr(0, colon);
        for (const auto& arg : body->signature().input_arg()) {
            if (arg.name() == input) {
                return input;
            }
        }
        const tensorflow::NodeDef* node = nullptr;
        for (const tensorflow::NodeDef& n : body->node_def()) {
            if (n.name() == name) {
                node = &n;
            }
        }
        // Of no node: the check tells it. Of the form of a body, mul:z:0: kept.
        if (!node ||
            (colon != std::string::npos && input.find(':', colon + 1) != std::string::npos)) {
            return input;
        }
        int index = 0;
        if (colon != std::string::npos) {
            const char* begin = input.data() + colon + 1;
            const char* end = input.data() + input.size();
            const auto [rest, error] = std::from_chars(begin, end, index);
            if (error != std::errc() || rest != end || index < 0) {
                return input; // such as mul:z, which the check refuses
            }
        }
        // The outputs of its op one by one: an arg of a list counts its size, of
        // N or of a list of types, which the node has as attributes.
        const tensorflow::OpDef def = op_defs_.Read(node->op(), graph);
        int first = 0;
        for (const auto& arg : def.output_arg()) {
            int size = 1;
            const auto value_of = [&](const std::string& key) -> const tensorflow::AttrValue* {
                const auto it = node->attr().find(key);

                return it == node->attr().end() ? nullptr : &it->second;
            };
            if (!arg.number_attr().empty()) {
                const tensorflow::AttrValue* n = value_of(arg.number_attr());
                size = n ? static_cast<int>(n->i()) : 1;
            } else if (!arg.type_list_attr().empty()) {
                const tensorflow::AttrValue* types = value_of(arg.type_list_attr());
                size = types ? types->list().type_size() : 1;
            }
            if (index < first + size) {
                return name + ":" + arg.name() + ":" + std::to_string(index - first);
            }
            first += size;
        }
        throw std::runtime_error(
            input + ": " + name + " has " + std::to_string(first) + " outputs, of its op " +
            node->op()
        );
    }

    void BodyBuilder::Infer(
        tensorflow::NodeDef& node,
        const tensorflow::OpDef& def,
        const tensorflow::GraphDef& graph,
        const std::string& function
    ) const {
        const tensorflow::FunctionDef* body = nullptr;
        for (const tensorflow::FunctionDef& f : graph.library().function()) {
            if (f.signature().name() == function) {
                body = &f;
            }
        }
        if (!body) {
            return;
        }
        std::vector<std::string> data;
        for (const std::string& input : node.input()) {
            if (!input.starts_with('^')) {
                data.push_back(input);
            }
        }
        auto& attrs = *node.mutable_attr();
        const int args = def.input_arg_size();
        size_t next = 0;
        for (int a = 0; a < args; ++a) {
            const auto& arg = def.input_arg(a);
            // The inputs of a list: N or its types if given, else all that the
            // args after it leave, one each.
            const size_t left = data.size() - std::min(data.size(), next);
            const size_t rest = static_cast<size_t>(args - a - 1);
            size_t size = 1;
            if (!arg.number_attr().empty()) {
                const auto it = attrs.find(arg.number_attr());
                size = it != attrs.end() ? static_cast<size_t>(it->second.i())
                                         : (left > rest ? left - rest : 0);
                if (it == attrs.end()) {
                    attrs[arg.number_attr()].set_i(static_cast<int64_t>(size));
                }
            } else if (!arg.type_list_attr().empty()) {
                const auto it = attrs.find(arg.type_list_attr());
                size = it != attrs.end() ? static_cast<size_t>(it->second.list().type_size())
                                         : (left > rest ? left - rest : 0);
                if (it == attrs.end()) {
                    auto* types = attrs[arg.type_list_attr()].mutable_list();
                    for (size_t i = next; i < next + size && i < data.size(); ++i) {
                        types->add_type(InputType(graph, *body, data[i]));
                    }
                }
            }
            if (!arg.type_attr().empty() && !attrs.contains(arg.type_attr())) {
                for (size_t i = next; i < next + size && i < data.size(); ++i) {
                    const tensorflow::DataType type = InputType(graph, *body, data[i]);
                    if (type != tensorflow::DT_INVALID) {
                        attrs[arg.type_attr()].set_type(type);
                        break;
                    }
                }
            }
            next += size;
        }
    }

    tensorflow::DataType BodyBuilder::InputType(
        const tensorflow::GraphDef& graph,
        const tensorflow::FunctionDef& body,
        const std::string& input
    ) const {
        for (const auto& arg : body.signature().input_arg()) {
            if (arg.name() == input) {
                return arg.type();
            }
        }
        const size_t first = input.find(':');
        const size_t second = first == std::string::npos ? first : input.find(':', first + 1);
        if (second == std::string::npos) {
            return tensorflow::DT_INVALID;
        }
        const std::string name = input.substr(0, first);
        const std::string output = input.substr(first + 1, second - first - 1);
        int index = 0;
        std::from_chars(input.data() + second + 1, input.data() + input.size(), index);
        for (const tensorflow::NodeDef& node : body.node_def()) {
            if (node.name() != name) {
                continue;
            }
            tensorflow::OpDef def;
            try {
                def = op_defs_.Read(node.op(), graph);
            } catch (const std::runtime_error&) {
                return tensorflow::DT_INVALID;
            }
            for (const auto& arg : def.output_arg()) {
                if (arg.name() != output) {
                    continue;
                }
                if (arg.type() != tensorflow::DT_INVALID) {
                    return arg.type();
                }
                const auto it = node.attr().find(
                    arg.type_attr().empty() ? arg.type_list_attr() : arg.type_attr()
                );
                if (it == node.attr().end()) {
                    return tensorflow::DT_INVALID;
                }
                if (it->second.value_case() == tensorflow::AttrValue::kType) {
                    return it->second.type();
                }
                const auto& types = it->second.list().type();

                return index < types.size() ? static_cast<tensorflow::DataType>(types[index])
                                            : tensorflow::DT_INVALID;
            }
        }

        return tensorflow::DT_INVALID;
    }

}
