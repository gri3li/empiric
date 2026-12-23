#include "cmd/empiric/handlers/node/inner/run_debugger.h"

#include <set>
#include <vector>

#include "inner/probe/mode.h"
#include "tfdbg/tfdbg.h"

namespace empiric::cmd::empiric::handlers::node {

void RunDebugger::Add(
    const RunSession& session,
    const tensorflow::GraphDef& def,
    const std::filesystem::path& root,
    const RunInputs& inputs,
    const std::string& mode,
    RunOutputs& outputs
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
    const std::string logdir = mount_reader_.Logdir(root);
    const std::string id = tfdbg::RunId(logdir);
    const std::string context = tfdbg::ContextId();
    const tfdbg::Instrumented added = tfdbg::Instrument(
        session.graph(),
        tfdbg::Needed(def, starts, given),
        ::empiric::inner::probe::Mode::ValueOf(mode, ::empiric::inner::probe::Mode::kModes),
        logdir,
        id,
        context
    );
    tfdbg::WriteGraph(logdir, id, context, def, session.graph(), added.ops);
    outputs.targets.insert(outputs.targets.end(), added.targets.begin(), added.targets.end());
    logger_.Info(
        "debug " + mode + ": " + std::to_string(added.tensors) + " tensors of " +
        std::to_string(added.ops.size()) + " nodes to " + logdir
    );
}

} // namespace empiric::cmd::empiric::handlers::node
