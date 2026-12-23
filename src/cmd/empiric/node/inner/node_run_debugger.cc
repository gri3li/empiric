#include "cmd/empiric/node/inner/node_run_debugger.h"

#include <set>
#include <vector>

#include "client/client.h"
#include "log/log.h"
#include "probe/probe.h"
#include "tfdbg/tfdbg.h"

namespace empiric {

void NodeRunDebugger::Add(
    const NodeRunSession& session,
    const tensorflow::GraphDef& def,
    const std::filesystem::path& root,
    const NodeRunInputs& inputs,
    const std::string& mode,
    NodeRunOutputs& outputs
) const {
    std::vector<std::string> starts;
    starts.reserve(outputs.fetches.size() + outputs.targets.size());
    for (const TF_Output output : outputs.fetches) {
        starts.emplace_back(TF_OperationName(output.oper));
    }
    for (TF_Operation* target : outputs.targets) {
        starts.emplace_back(TF_OperationName(target));
    }
    std::set<std::string> given;
    for (const TF_Output output : inputs.fed) {
        given.insert(TF_OperationName(output.oper));
    }
    const std::string logdir = client::Logdir(root);
    const std::string id = tfdbg::RunId(logdir);
    const std::string context = tfdbg::ContextId();
    const tfdbg::Instrumented added = tfdbg::Instrument(
        session.graph(),
        tfdbg::Needed(def, starts, given),
        probe::ModeOf(mode, probe::kModes),
        logdir,
        id,
        context
    );
    tfdbg::WriteGraph(logdir, id, context, def, session.graph(), added.ops);
    outputs.targets.insert(outputs.targets.end(), added.targets.begin(), added.targets.end());
    log::Info(
        "debug " + mode + ": " + std::to_string(added.tensors) + " tensors of " +
        std::to_string(added.ops.size()) + " nodes to " + logdir
    );
}

} // namespace empiric
