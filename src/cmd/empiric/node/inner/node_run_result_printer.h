// The results of a run: each output printed to stdout, its sum with --stat, or
// written to its files.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/node/inner/node_run_fetches.h"
#include "cmd/empiric/node/inner/node_run_outputs.h"
#include "cmd/empiric/node/inner/node_run_stat_formatter.h"
#include "tensor/tensor.h"

namespace empiric {

class NodeRunResultPrinter {
public:
    // `formatter` must outlive the printer.
    explicit NodeRunResultPrinter(const NodeRunStatFormatter& formatter)
        : formatter_(formatter) {}

    // `results` are the tensors of fetches.asked; `mode` is that of --stat.
    // Throws std::runtime_error for a file that cannot be written.
    void Print(
        const NodeRunOutputs& outputs,
        const NodeRunFetches& fetches,
        const std::vector<tensor::Tensor>& results,
        const std::string& mode
    ) const;

private:
    std::string OutputName(TF_Output output) const;

    const NodeRunStatFormatter& formatter_;
};

} // namespace empiric
