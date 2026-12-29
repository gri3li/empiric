#include "cmd/empiricd/inner/files/op_store.h"

#include <set>

#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    OpStore::OpStore(
        const Info& info,
        const ::empiric::inner::op::Registry& registry,
        const ::empiric::inner::op::DetailsFormatter& details
    )
        : details_(details) {
        std::set<std::string> custom;
        const auto add = [this](const std::string& library, const tensorflow::OpDef& op) {
            if (!op.name().starts_with('_')) {
                libraries_[library].emplace(op.name(), Op{.def = op});
            }
        };
        for (const OpLibrary& library : info.op_libraries) {
            libraries_[library.name]; // one with no op is there too
            for (const tensorflow::OpDef& op : library.ops.op()) {
                custom.insert(op.name());
                add(library.name, op);
            }
        }
        const tensorflow::OpList all = registry.All();
        for (const tensorflow::OpDef& op : all.op()) {
            if (!custom.contains(op.name())) {
                add(::empiric::inner::layout::Location::kTensorFlow, op);
            }
        }
    }

    std::vector<std::string> OpStore::Libraries() const {
        std::vector<std::string> names;
        names.reserve(libraries_.size());
        for (const auto& [name, library] : libraries_) {
            names.push_back(name);
        }

        return names;
    }

    bool OpStore::Has(const std::string& library) const {
        return libraries_.contains(library);
    }

    std::vector<std::string> OpStore::Ops(const std::string& library) const {
        std::vector<std::string> names;
        const Library& ops = libraries_.at(library);
        names.reserve(ops.size());
        for (const auto& [name, op] : ops) {
            names.push_back(name);
        }

        return names;
    }

    std::optional<std::string> OpStore::Text(
        const std::string& library,
        const std::string& op
    ) const {
        const auto ops = libraries_.find(library);
        if (ops == libraries_.end()) {
            return std::nullopt;
        }
        const auto it = ops->second.find(op);
        if (it == ops->second.end()) {
            return std::nullopt;
        }

        const std::lock_guard lock(mutex_);
        if (it->second.text.empty()) {
            it->second.text = details_.Format(it->second.def);
        }

        return it->second.text;
    }

}
