#include "inner/op/registry.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>

#include "inner/tf/status.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/kernel_def.pb.h"

namespace empiric::inner::op {

    tensorflow::OpList Registry::All() const {
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_GetAllOpList(),
            TF_DeleteBuffer
        );
        tensorflow::OpList list;
        list.ParseFromArray(buffer->data, static_cast<int>(buffer->length));

        return list;
    }

    tensorflow::OpDef Registry::Get(const std::string& name) const {
        const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> graph(
            TF_NewGraph(),
            TF_DeleteGraph
        );
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_NewBuffer(),
            TF_DeleteBuffer
        );
        tf::Status status;
        TF_GraphGetOpDef(graph.get(), name.c_str(), buffer.get(), status.get());
        if (TF_GetCode(status.get()) != TF_OK) {
            const std::vector<std::string> similar = Similar(name);
            std::string hint;
            for (const std::string& one : similar) {
                hint += (hint.empty() ? "" : ", ") + one;
            }
            throw std::runtime_error(
                "no op " + name + " in TensorFlow\nhint: " +
                (hint.empty() ? std::string("the names of ops are as MatMul, case counts")
                              : "did you mean " + hint + "?")
            );
        }
        tensorflow::OpDef def;
        def.ParseFromArray(buffer->data, static_cast<int>(buffer->length));

        return def;
    }

    bool Registry::Has(const std::string& name) const {
        const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> graph(
            TF_NewGraph(),
            TF_DeleteGraph
        );
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_NewBuffer(),
            TF_DeleteBuffer
        );
        tf::Status status;
        TF_GraphGetOpDef(graph.get(), name.c_str(), buffer.get(), status.get());

        return TF_GetCode(status.get()) == TF_OK;
    }

    std::vector<std::string> Registry::Devices(const std::string& name) const {
        tf::Status status;
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_GetRegisteredKernelsForOp(name.c_str(), status.get()),
            TF_DeleteBuffer
        );
        status.Check("the kernels of " + name);
        tensorflow::KernelList kernels;
        kernels.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
        std::set<std::string> devices;
        for (const tensorflow::KernelDef& kernel : kernels.kernel()) {
            // XLA_CPU_JIT and the like are of the compiler, not to place a node on,
            // and are there only once a graph has run in this process.
            if (!kernel.device_type().starts_with("XLA_")) {
                devices.insert(kernel.device_type());
            }
        }

        return {devices.begin(), devices.end()};
    }

    std::vector<std::string> Registry::Similar(const std::string& name) const {
        const tensorflow::OpList list = All();
        const std::string wanted = Lower(name);
        // By the distance of their lower case, near enough for a typo, the
        // nearest first; or else those that have it in their name, the shortest
        // first. Internal ops, _Send and the like, are not.
        const size_t near = std::max<size_t>(1, wanted.size() / 4);
        std::vector<std::pair<size_t, std::string>> found;
        std::vector<std::pair<size_t, std::string>> containing;
        for (const tensorflow::OpDef& def : list.op()) {
            const std::string& other = def.name();
            if (other.starts_with('_')) {
                continue;
            }
            const std::string lower = Lower(other);
            const size_t distance = Distance(wanted, lower);
            if (distance <= near) {
                found.emplace_back(distance, other);
            } else if (wanted.size() >= 3 && lower.find(wanted) != std::string::npos) {
                containing.emplace_back(other.size(), other);
            }
        }
        if (found.empty()) {
            found = std::move(containing);
        }
        std::sort(found.begin(), found.end());
        std::vector<std::string> names;
        for (size_t i = 0; i < found.size() && i < 5; ++i) {
            names.push_back(found[i].second);
        }

        return names;
    }

    std::vector<std::string> Registry::Inferred(const tensorflow::OpDef& def) {
        std::vector<std::string> names;
        for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
            for (const std::string& name :
                 {arg.type_attr(), arg.number_attr(), arg.type_list_attr()}) {
                if (!name.empty()) {
                    names.push_back(name);
                }
            }
        }

        return names;
    }

    std::string Registry::Lower(std::string text) {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        return text;
    }

    size_t Registry::Distance(const std::string& a, const std::string& b) {
        std::vector<size_t> row(b.size() + 1);
        for (size_t j = 0; j <= b.size(); ++j) {
            row[j] = j;
        }
        for (size_t i = 1; i <= a.size(); ++i) {
            size_t diagonal = row[0];
            row[0] = i;
            for (size_t j = 1; j <= b.size(); ++j) {
                const size_t above = row[j];
                row[j] = std::min(
                    {row[j] + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)}
                );
                diagonal = above;
            }
        }

        return row[b.size()];
    }

}
