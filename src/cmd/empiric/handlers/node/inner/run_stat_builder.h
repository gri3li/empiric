// The fetches of a run: with --stat, a probe (inner/probe/) sums up each
// output that is printed on the server, and only the sum comes to the client.

#pragma once

#include <string>

#include "cmd/empiric/handlers/node/inner/run_fetches.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"
#include "inner/probe/builder.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunStatBuilder {
      public:
        // `probes` must outlive it.
        explicit RunStatBuilder(const ::empiric::inner::probe::Builder& probes)
            : probes_(probes) {}

        // Adds the sums of `mode`, "" for none, to the graph of `session`. An
        // output the mode does not take runs as a target of `outputs`, as without
        // --stat, and is not fetched. The fetches of `outputs` stay, for the
        // names, --debug and the hints.
        RunFetches Build(
            const RunSession& session,
            const std::string& mode,
            RunOutputs& outputs
        ) const;

      private:
        const ::empiric::inner::probe::Builder& probes_;
    };

}
