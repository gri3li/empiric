#include "inner/definition/area.h"

#include "inner/definition/edit_error.h"
#include "inner/definition/input.h"

namespace empiric::inner::definition {

    using google::protobuf::RepeatedPtrField;
    using tensorflow::FunctionDef;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    Area Area::Of(GraphDef& def, const std::string& function) {
        if (function.empty()) {
            return {.nodes = def.mutable_node()};
        }
        FunctionDef* found = FindFunction(def, function);
        if (!found) {
            throw EditError(Fault::kNotFound, "no function " + function);
        }
        Area area{.nodes = found->mutable_node_def(), .function = found};
        for (const auto& arg : found->signature().input_arg()) {
            area.arguments.insert(arg.name());
        }

        return area;
    }

    FunctionDef* Area::FindFunction(GraphDef& def, const std::string& name) {
        for (FunctionDef& function : *def.mutable_library()->mutable_function()) {
            if (function.signature().name() == name) {
                return &function;
            }
        }

        return nullptr;
    }

    std::set<std::string> Area::Names(const RepeatedPtrField<NodeDef>& nodes) {
        std::set<std::string> names;
        for (const NodeDef& node : nodes) {
            names.insert(node.name());
        }

        return names;
    }

    int Area::Find(const std::string& name) const {
        for (int i = 0; i < nodes->size(); ++i) {
            if (nodes->Get(i).name() == name) {
                return i;
            }
        }

        return -1;
    }

    bool Area::IsArgument(const std::string& input) const {
        return function && Input::IsArgument(input) && arguments.contains(input);
    }

    std::set<std::string> Area::Referred(const NodeDef& node) const {
        std::set<std::string> names;
        for (const std::string& input : node.input()) {
            if (!IsArgument(input)) {
                names.insert(Input::Node(input));
            }
        }
        const auto it = node.attr().find("_class");
        if (it != node.attr().end()) {
            for (const std::string& value : it->second.list().s()) {
                if (value.starts_with(kColocation)) {
                    names.insert(value.substr(std::string(kColocation).size()));
                }
            }
        }

        return names;
    }

    std::set<std::string> Area::Returned() const {
        std::set<std::string> names;
        if (!function) {
            return names;
        }
        for (const auto& [key, value] : function->ret()) {
            if (!IsArgument(value)) {
                names.insert(Input::Node(value));
            }
        }
        for (const auto& [key, value] : function->control_ret()) {
            names.insert(value);
        }

        return names;
    }

    void Area::Rename(const Renaming& rename) {
        for (NodeDef& node : *nodes) {
            const std::string name = rename(node.name());
            if (!name.empty()) {
                node.set_name(name);
            }
            for (std::string& input : *node.mutable_input()) {
                if (IsArgument(input)) {
                    continue;
                }
                const std::string target = rename(Input::Node(input));
                if (!target.empty()) {
                    input = Renamed(input, target);
                }
            }
            const auto it = node.mutable_attr()->find("_class");
            if (it != node.mutable_attr()->end()) {
                for (std::string& value : *it->second.mutable_list()->mutable_s()) {
                    if (value.starts_with(kColocation)) {
                        const std::string target = rename(
                            value.substr(std::string(kColocation).size())
                        );
                        if (!target.empty()) {
                            value = std::string(kColocation) + target;
                        }
                    }
                }
            }
        }
        if (!function) {
            return;
        }
        for (auto& [key, value] : *function->mutable_ret()) {
            if (!IsArgument(value)) {
                const std::string target = rename(Input::Node(value));
                if (!target.empty()) {
                    value = Renamed(value, target);
                }
            }
        }
        for (auto& [key, value] : *function->mutable_control_ret()) {
            const std::string target = rename(value);
            if (!target.empty()) {
                value = target;
            }
        }
    }

    std::string Area::Renamed(const std::string& input, const std::string& target) {
        std::string renamed = input.starts_with('^') ? "^" : "";
        renamed += target;
        const size_t colon = input.find(':');
        if (colon != std::string::npos) {
            renamed.append(input, colon);
        }

        return renamed;
    }

}
