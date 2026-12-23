// A node of a mount run on its server, as empiric node run does: this process
// reads graph.pbtxt once, opens its own session and runs there.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/node/inner/node_run_debugger.h"
#include "cmd/empiric/node/inner/node_run_hint_builder.h"
#include "cmd/empiric/node/inner/node_run_input_reader.h"
#include "cmd/empiric/node/inner/node_run_output_parser.h"
#include "cmd/empiric/node/inner/node_run_result_printer.h"
#include "cmd/empiric/node/inner/node_run_signal_watcher.h"
#include "cmd/empiric/node/inner/node_run_stat_builder.h"

namespace empiric {

class NodeRunner {
public:
    struct Settings {
        std::vector<std::string> inputs{}; // name=value
        std::vector<std::string> outputs{}; // more than the node
        std::string debug{}; // the mode of --debug, "" for none
        std::string stat{}; // the mode of --stat, "" for none
    };

    // The dependencies must outlive the runner.
    NodeRunner(
        const NodeRunSignalWatcher& signals,
        const NodeRunOutputParser& outputs,
        const NodeRunInputReader& inputs,
        const NodeRunDebugger& debugger,
        const NodeRunStatBuilder& stats,
        const NodeRunHintBuilder& hints,
        const NodeRunResultPrinter& printer
    )
        : signals_(signals)
        , outputs_(outputs)
        , inputs_(inputs)
        , debugger_(debugger)
        , stats_(stats)
        , hints_(hints)
        , printer_(printer) {}

    // Runs the node of the file `file`. Throws CLI::ValidationError for a
    // wrong name or value, std::runtime_error, or tf::Error with a hint, for
    // a run that fails.
    void Run(const std::string& file, const Settings& settings) const;

private:
    const NodeRunSignalWatcher& signals_;
    const NodeRunOutputParser& outputs_;
    const NodeRunInputReader& inputs_;
    const NodeRunDebugger& debugger_;
    const NodeRunStatBuilder& stats_;
    const NodeRunHintBuilder& hints_;
    const NodeRunResultPrinter& printer_;
};

} // namespace empiric
