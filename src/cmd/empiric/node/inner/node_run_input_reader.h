// The values of --input name=value of a run, read: the text as it is, from the
// file after @, from stdin for @-, or a tensor of a .npy or .pb file.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/node/inner/node_run_inputs.h"
#include "cmd/empiric/node/inner/node_run_session.h"

namespace empiric {

class NodeRunInputReader {
public:
    // Throws CLI::ValidationError for a value that does not fit.
    NodeRunInputs Read(const NodeRunSession& session, const std::vector<std::string>& inputs) const;

private:
    // The text of a value: as it is, from the file after @, or from stdin for
    // @-.
    std::string ValueText(const std::string& value) const;
};

} // namespace empiric
