#include "cmd/empiric/handlers/node/inner/run_debugger.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <set>
#include <unistd.h>
#include <vector>

#include "inner/probe/mode.h"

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
        const std::string id = RunId(logdir);
        const std::string context = ContextId();
        const RunInstrumenter::Instrumented added = instrumenter_.Instrument(
            session.graph(),
            instrumenter_.Needed(def, starts, given),
            ::empiric::inner::probe::Mode::ValueOf(mode, ::empiric::inner::probe::Mode::kModes),
            logdir,
            id,
            context
        );
        graph_writer_.Write(logdir, id, context, def, session.graph(), added.ops);
        outputs.targets.insert(outputs.targets.end(), added.targets.begin(), added.targets.end());
        logger_.Info(
            "debug " + mode + ": " + std::to_string(added.tensors) + " tensors of " +
            std::to_string(added.ops.size()) + " nodes to " + logdir
        );
    }

    std::string RunDebugger::Hash(const std::string& text) {
        uint64_t hash = 14695981039346656037ULL;
        for (const char c : text) {
            hash ^= static_cast<unsigned char>(c);
            hash *= 1099511628211ULL;
        }
        char hex[17];
        std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(hash));

        return hex;
    }

    std::string RunDebugger::RunId(const std::string& logdir) {
        return "empiric-" + Hash(logdir);
    }

    std::string RunDebugger::ContextId() {
        const auto now = std::chrono::system_clock::now().time_since_epoch();

        return "empiric-" +
            Hash(std::to_string(getpid()) + "-" +
                 std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()));
    }

}
