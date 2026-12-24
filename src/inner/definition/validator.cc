#include "inner/definition/validator.h"

#include <cctype>
#include <set>

#include "inner/layout/location.h"
#include "tensorflow/core/framework/op.h"

namespace empiric::inner::definition {

    using tensorflow::AttrValue;
    using tensorflow::FunctionDef;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    void Validator::Check(const GraphDef& def) const {
        const Area area{.nodes = nullptr}; // of the graph: no arguments
        std::set<std::string> names;
        for (const NodeDef& node : def.node()) {
            CheckName(node.name());
            if (!names.insert(node.name()).second) {
                throw EditError(Fault::kInvalid, "two nodes " + node.name());
            }
        }
        for (const NodeDef& node : def.node()) {
            for (const std::string& name : area.Referred(node)) {
                if (!names.contains(name)) {
                    throw EditError(Fault::kInvalid, node.name() + ": no node " + name);
                }
            }
            CheckTemporary(area, node);
            CheckCalled(def, node);
        }
        for (const FunctionDef& function : def.library().function()) {
            for (const NodeDef& node : function.node_def()) {
                CheckCalled(def, node);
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

    void Validator::CheckCalled(const GraphDef& def, const NodeDef& node) const {
        for (const auto& [key, value] : node.attr()) {
            Functions(value, [&](const std::string& function) {
                for (const FunctionDef& f : def.library().function()) {
                    if (f.signature().name() == function) {
                        return;
                    }
                }
                const tensorflow::OpRegistrationData* op = nullptr;
                if (tensorflow::OpRegistry::Global()->LookUp(function, &op).ok()) {
                    return;
                }
                std::string message = node.name();
                message.append(": ").append(key).append(": no function ").append(function);
                message.append("; empiric fn mk makes it");
                throw EditError(Fault::kInvalid, message);
            });
        }
    }

    void Validator::CheckTemporary(const Area& area, const NodeDef& node, Fault fault) const {
        if (area.function || layout::Location::IsTemporary(node.name())) {
            return;
        }
        for (const std::string& name : area.Referred(node)) {
            if (layout::Location::IsTemporary(name)) {
                throw EditError(
                    fault,
                    node.name() + " takes " + name + ", a temporary node: a node out of " +
                        layout::Location::kTemporary + "/ cannot take one"
                );
            }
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
