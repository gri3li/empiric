// The node of a run and its --output, x, x:1, ^x or x:1=@x.npy, as what the
// run fetches.

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunOutputParser {
      public:
        // The outputs of `node`, then those of `outputs`. An output to a file is
        // not printed, the node's own too; one may go to several files. Throws
        // CLI::ValidationError.
        RunOutputs Parse(
            const RunSession& session,
            const std::string& node,
            const std::vector<std::string>& outputs
        ) const;

        // An --output split at its =@: "x:1=@x.npy" gives "x:1" and "x.npy"; "x"
        // gives "x" and "", printed.
        std::pair<std::string, std::string> Split(const std::string& output) const;
    };

}
