#include "cmd/empiric/handlers/node/inner/run_instrumenter.h"

#include <deque>
#include <map>

#include "inner/definition/input.h"
#include "inner/tf/status.h"

namespace empiric::cmd::empiric::handlers::node {

    std::set<std::string> RunInstrumenter::Needed(
        const tensorflow::GraphDef& def,
        const std::vector<std::string>& starts,
        const std::set<std::string>& fed
    ) const {
        std::map<std::string, const tensorflow::NodeDef*> nodes;
        for (const tensorflow::NodeDef& node : def.node()) {
            nodes[node.name()] = &node;
        }
        std::set<std::string> needed;
        std::deque<std::string> queue(starts.begin(), starts.end());
        while (!queue.empty()) {
            const std::string name = queue.front();
            queue.pop_front();
            const auto it = nodes.find(name);
            if (it == nodes.end() || !needed.insert(name).second || fed.contains(name)) {
                continue;
            }
            for (const std::string& input : it->second->input()) {
                queue.push_back(
                    ::empiric::inner::definition::Input::Node(
                        input.starts_with('^') ? input.substr(1) : input
                    )
                );
            }
        }

        return needed;
    }

    RunInstrumenter::Instrumented RunInstrumenter::Instrument(
        TF_Graph* graph,
        const std::set<std::string>& names,
        int mode,
        const std::string& logdir,
        const std::string& run,
        const std::string& context
    ) const {
        Instrumented result;
        const std::string url = "file://" + logdir;
        const char* urls[] = {url.c_str()};
        const size_t lengths[] = {url.size()};
        for (const std::string& name : names) {
            TF_Operation* op = TF_GraphOperationByName(graph, name.c_str());
            if (!op) {
                continue;
            }
            bool any = false;
            for (int slot = 0; slot < TF_OperationNumOutputs(op); ++slot) {
                const TF_Output output = {op, slot};
                if (!probes_.Takes(mode, output)) {
                    continue;
                }
                const std::string prefix = "empiric_debug/" + name + "/" + std::to_string(slot);
                // The probe sums the tensor up; the identity writes the sum.
                const TF_Output tensor =
                    probes_.Add(graph, output, mode, result.tensors, prefix + "/summary");
                const std::string identity = prefix + "/identity";
                TF_OperationDescription* d = TF_NewOperation(
                    graph,
                    "DebugIdentityV2",
                    identity.c_str()
                );
                TF_AddInput(d, tensor);
                TF_SetAttrString(d, "tfdbg_context_id", context.data(), context.size());
                TF_SetAttrString(d, "op_name", name.data(), name.size());
                TF_SetAttrInt(d, "output_slot", slot);
                TF_SetAttrInt(d, "tensor_debug_mode", mode);
                TF_SetAttrStringList(
                    d,
                    "debug_urls",
                    reinterpret_cast<const void* const*>(urls),
                    lengths,
                    1
                );
                TF_SetAttrInt(d, "circular_buffer_size", -1);
                TF_SetAttrString(d, "tfdbg_run_id", run.data(), run.size());
                result.targets.push_back(Finish(d, identity));
                ++result.tensors;
                any = true;
            }
            if (any) {
                result.ops.push_back(name);
            }
        }

        return result;
    }

    TF_Operation* RunInstrumenter::Finish(
        TF_OperationDescription* description,
        const std::string& name
    ) {
        ::empiric::inner::tf::Status status;
        TF_Operation* op = TF_FinishOperation(description, status.get());
        status.Check(name);

        return op;
    }

}
