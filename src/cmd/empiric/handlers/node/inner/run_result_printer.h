// The results of a run: each output printed to stdout, its sum with --stat, or
// written to its files.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_fetches.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_stat_formatter.h"
#include "tensor/tensor.h"

namespace empiric::cmd::empiric::handlers::node {

class RunResultPrinter {
public:
    // `formatter` must outlive the printer.
    explicit RunResultPrinter(const RunStatFormatter& formatter)
        : formatter_(formatter) {}

    // `results` are the tensors of fetches.asked; `mode` is that of --stat.
    // Throws std::runtime_error for a file that cannot be written.
    void Print(
        const RunOutputs& outputs,
        const RunFetches& fetches,
        const std::vector<::empiric::tensor::Tensor>& results,
        const std::string& mode
    ) const;

private:
    std::string OutputName(TF_Output output) const;

    const RunStatFormatter& formatter_;
};

} // namespace empiric::cmd::empiric::handlers::node
