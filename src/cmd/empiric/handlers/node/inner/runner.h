// A node of a mount run on its server, as empiric node run does: this process
// reads graph.pbtxt once, opens its own session with the part of the graph that
// the run needs, and runs there.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_debugger.h"
#include "cmd/empiric/handlers/node/inner/run_hint_builder.h"
#include "cmd/empiric/handlers/node/inner/run_input_reader.h"
#include "cmd/empiric/handlers/node/inner/run_output_parser.h"
#include "cmd/empiric/handlers/node/inner/run_result_printer.h"
#include "cmd/empiric/handlers/node/inner/run_signal_watcher.h"
#include "cmd/empiric/handlers/node/inner/run_stat_builder.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiric::handlers::node {

    class Runner {
      public:
        struct Settings {
            std::vector<std::string> inputs{}; // name=value
            std::vector<std::string> outputs{}; // more than the node
            std::string debug{}; // the mode of --debug, "" for none
            std::string stat{}; // the mode of --stat, "" for none
        };

        // What it takes must outlive it.
        Runner(
            const RunSignalWatcher& signals,
            const RunOutputParser& outputs,
            const RunInputReader& inputs,
            const RunDebugger& debugger,
            const RunStatBuilder& stats,
            const RunHintBuilder& hints,
            const RunResultPrinter& printer,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::graph::PartExtractor& parts,
            const ::empiric::inner::definition::Completer& completer,
            const ::empiric::inner::log::Logger& logger
        )
            : signals_(signals)
            , outputs_(outputs)
            , inputs_(inputs)
            , debugger_(debugger)
            , stats_(stats)
            , hints_(hints)
            , printer_(printer)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , parts_(parts)
            , completer_(completer)
            , logger_(logger) {}

        // Runs the node of the file `file`. Throws CLI::ValidationError for a
        // wrong name or value, std::runtime_error, or tf::Error with a hint, for
        // a run that fails.
        void Run(const std::string& file, const Settings& settings) const;

      private:
        // The nodes that `settings` name in --output.
        std::set<std::string> OutputNodes(const Settings& settings) const;
        // The nodes that `settings` name in --input.
        static std::set<std::string> InputNodes(const Settings& settings);

        const RunSignalWatcher& signals_;
        const RunOutputParser& outputs_;
        const RunInputReader& inputs_;
        const RunDebugger& debugger_;
        const RunStatBuilder& stats_;
        const RunHintBuilder& hints_;
        const RunResultPrinter& printer_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const inner::graph::PartExtractor& parts_;
        const ::empiric::inner::definition::Completer& completer_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
