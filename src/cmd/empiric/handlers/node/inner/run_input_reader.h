// The values of --input name=value of a run, read: the text as it is, from the
// file after @, from stdin for @-, or a tensor of a .npy or .pb file.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_inputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"

namespace empiric::cmd::empiric::handlers::node {

class RunInputReader {
public:
    // Throws CLI::ValidationError for a value that does not fit.
    RunInputs Read(const RunSession& session, const std::vector<std::string>& inputs) const;

private:
    // The name of a type, as TensorFlow tells it: float, double.
    static std::string TypeName(TF_DataType type);

    // The text of a value: as it is, from the file after @, or from stdin for
    // @-.
    std::string ValueText(const std::string& value) const;
};

} // namespace empiric::cmd::empiric::handlers::node
