#include "cmd/empiric/inner/attr/editor.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace empiric::cmd::empiric::inner::attr {

    tensorflow::DataType Editor::Set(
        tensorflow::NodeDef& node,
        const tensorflow::OpDef& def,
        const std::vector<std::string>& pairs
    ) const {
        tensorflow::DataType guessed = tensorflow::DT_INVALID;
        // The type a tensor had, to see whether --attr dtype changes it.
        const auto before = node.attr().find("dtype");
        const tensorflow::DataType had = before != node.attr().end() ? before->second.type()
                                                                     : tensorflow::DT_INVALID;
        // A tensor comes after the others, so that its dtype is known.
        std::vector<std::pair<const tensorflow::OpDef::AttrDef*, std::string>> tensors;
        for (const std::string& pair : pairs) {
            const size_t eq = pair.find('=');
            if (eq == std::string::npos || eq == 0) {
                throw std::invalid_argument(pair + ": not name=value");
            }
            const std::string key = pair.substr(0, eq);
            const std::string text = pair.substr(eq + 1);
            const tensorflow::OpDef::AttrDef* found = Find(def, key);
            if (!found) {
                std::string names;
                for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
                    names += (names.empty() ? "" : ", ") + attr.name();
                }
                std::string message = key + ": ";
                message += def.name() + " has no attribute " + key;
                message += names.empty() ? ", it has none" : "; it has " + names;
                throw std::invalid_argument(message);
            }
            if (found->type() == "tensor") {
                tensors.emplace_back(found, text);
                continue;
            }
            try {
                (*node.mutable_attr())[key] = parser_.Parse(*found, text, node);
            } catch (const std::invalid_argument& error) {
                throw std::invalid_argument(key + ": " + error.what());
            }
        }
        for (const auto& [attr, text] : tensors) {
            tensorflow::AttrValue value;
            try {
                value = parser_.Parse(*attr, text, node);
            } catch (const std::invalid_argument& error) {
                throw std::invalid_argument(attr->name() + ": " + error.what());
            }
            const tensorflow::OpDef::AttrDef* dtype = Find(def, "dtype");
            if (value.has_tensor() && dtype && dtype->type() == "type" &&
                !node.attr().contains("dtype")) {
                (*node.mutable_attr())["dtype"].set_type(value.tensor().dtype());
                guessed = value.tensor().dtype();
            }
            (*node.mutable_attr())[attr->name()] = value;
        }
        // A new dtype without a new value: the value of the node becomes of it,
        // or the node would say one type and hold another.
        const auto now = node.attr().find("dtype");
        if (now == node.attr().end() || now->second.value_case() != tensorflow::AttrValue::kType ||
            now->second.type() == had) {
            return guessed;
        }
        for (auto& [name, value] : *node.mutable_attr()) {
            const bool given = std::any_of(tensors.begin(), tensors.end(), [&](const auto& tensor) {
                return tensor.first->name() == name;
            });
            if (value.has_tensor() && !given && value.tensor().dtype() != now->second.type()) {
                try {
                    *value.mutable_tensor() = converter_.Convert(
                        value.tensor(),
                        now->second.type()
                    );
                } catch (const std::invalid_argument& error) {
                    throw std::invalid_argument("dtype: " + std::string(error.what()));
                }
            }
        }

        return guessed;
    }

    const tensorflow::OpDef::AttrDef* Editor::Find(
        const tensorflow::OpDef& def,
        const std::string& name
    ) {
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            if (attr.name() == name) {
                return &attr;
            }
        }

        return nullptr;
    }

}
