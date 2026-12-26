#include "inner/definition/validator.h"

#include <cctype>
#include <set>

namespace empiric::inner::definition {

    using tensorflow::AttrValue;
    using tensorflow::FunctionDef;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    void Validator::Check(const GraphDef& def) const {
        for (const NodeDef& node : def.node()) {
            CheckName(node.name());
        }
        CheckOnce(def.node(), "");
        std::set<std::string> names;
        for (const FunctionDef& function : def.library().function()) {
            const std::string& name = function.signature().name();
            if (!names.insert(name).second) {
                throw EditError(Fault::kInvalid, "two functions " + name);
            }
            CheckOnce(function.node_def(), " in the function " + name);
        }
    }

    void Validator::CheckOnce(
        const google::protobuf::RepeatedPtrField<NodeDef>& nodes,
        const std::string& where
    ) {
        std::set<std::string> names;
        for (const NodeDef& node : nodes) {
            if (!names.insert(node.name()).second) {
                std::string message = "two nodes " + node.name();
                message += where;
                throw EditError(Fault::kInvalid, message);
            }
        }
    }

    bool Validator::IsValidName(const std::string& name) const {
        if (name.empty() ||
            (!std::isalnum(static_cast<unsigned char>(name[0])) && name[0] != '.')) {
            return false;
        }
        for (size_t i = 0; i < name.size(); ++i) {
            const char c = name[i];
            const bool ok = std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.' ||
                c == '-' || c == '/' || c == '>';
            if (!ok || (c == '/' && (i + 1 == name.size() || name[i + 1] == '/'))) {
                return false;
            }
        }

        return true;
    }

    bool Validator::IsValidFunctionName(const std::string& name) const {
        if (name.empty() || name[0] == '.' || name[0] == '-') {
            return false;
        }
        for (const char c : name) {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '.' && c != '-') {
                return false;
            }
        }

        return true;
    }

    void Validator::CheckName(const std::string& name) const {
        if (!IsValidName(name)) {
            throw EditError(Fault::kInvalid, "a bad name of a node: '" + name + "'");
        }
    }

    void Validator::CheckFunctionName(const std::string& name) const {
        if (!IsValidFunctionName(name)) {
            throw EditError(Fault::kInvalid, "a bad name of a function: '" + name + "'");
        }
    }

    void Validator::Functions(
        const AttrValue& value,
        const std::function<void(const std::string&)>& f
    ) {
        if (value.has_func()) {
            f(value.func().name());
        }
        for (const auto& func : value.list().func()) {
            f(func.name());
        }
    }

}
