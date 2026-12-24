#include "cmd/empiric/handlers/node/inner/run_stat_builder.h"

#include <map>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_stat_formatter.h"
#include "inner/probe/mode.h"

namespace empiric::cmd::empiric::handlers::node {

    RunFetches RunStatBuilder::Build(
        const RunSession& session,
        const std::string& mode,
        RunOutputs& outputs
    ) const {
        RunFetches result;
        std::vector<TF_Output> fetched = outputs.fetches;
        result.untaken.assign(outputs.fetches.size(), false);
        result.summing = mode.empty()
            ? 0
            : ::empiric::inner::probe::Mode::ValueOf(mode, RunStatFormatter::Modes());
        if (result.summing != 0) {
            std::map<std::string, TF_Output> sums;
            for (size_t i = 0; i < outputs.fetches.size(); ++i) {
                if (!outputs.files[i].empty()) {
                    continue;
                }
                if (!probes_.Takes(result.summing, outputs.fetches[i])) {
                    result.untaken[i] = true;
                    outputs.targets.push_back(outputs.fetches[i].oper);
                    fetched[i] = {nullptr, 0}; // not fetched
                    continue;
                }
                const std::string name = "empiric_stat/" +
                    std::string(TF_OperationName(outputs.fetches[i].oper)) + "/" +
                    std::to_string(outputs.fetches[i].index);
                if (!sums.contains(name)) {
                    sums[name] = probes_.Add(
                        session.graph(),
                        outputs.fetches[i],
                        result.summing,
                        static_cast<int>(i),
                        name
                    );
                }
                fetched[i] = sums[name];
            }
        }
        // What is fetched, and where each output's tensor is in the results.
        result.at.assign(outputs.fetches.size(), 0);
        for (size_t i = 0; i < fetched.size(); ++i) {
            if (fetched[i].oper != nullptr) {
                result.at[i] = result.asked.size();
                result.asked.push_back(fetched[i]);
            }
        }

        return result;
    }

}
