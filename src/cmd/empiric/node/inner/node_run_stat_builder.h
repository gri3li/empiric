// The fetches of a run: with --stat, a probe (src/lib/probe) sums up each
// output that is printed on the server, and only the sum comes to the client.

#pragma once

#include <string>

#include "cmd/empiric/node/inner/node_run_fetches.h"
#include "cmd/empiric/node/inner/node_run_outputs.h"
#include "cmd/empiric/node/inner/node_run_session.h"

namespace empiric {

class NodeRunStatBuilder {
public:
    // Adds the sums of `mode`, "" for none, to the graph of `session`. An
    // output the mode does not take runs as a target of `outputs`, as without
    // --stat, and is not fetched. The fetches of `outputs` stay, for the
    // names, --debug and the hints.
    NodeRunFetches
    Build(const NodeRunSession& session, const std::string& mode, NodeRunOutputs& outputs) const;
};

} // namespace empiric
