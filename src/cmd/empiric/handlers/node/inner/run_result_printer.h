// The results of a run: each output printed to stdout, its sum with --stat, or
// written to its files.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_fetches.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_stat_formatter.h"
#include "inner/probe/converter.h"
#include "inner/tensor/formatter.h"
#include "inner/tensor/tensor.h"
#include "inner/tensor/writer.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunResultPrinter {
      public:
        // What it takes must outlive it.
        RunResultPrinter(
            const RunStatFormatter& formatter,
            const ::empiric::inner::tensor::Formatter& tensor_formatter,
            const ::empiric::inner::tensor::Writer& tensor_writer,
            const ::empiric::inner::probe::Converter& converter
        )
            : formatter_(formatter)
            , tensor_formatter_(tensor_formatter)
            , tensor_writer_(tensor_writer)
            , converter_(converter) {}

        // `results` are the tensors of fetches.asked; `mode` is that of --stat.
        // Throws std::runtime_error for a file that cannot be written.
        void Print(
            const RunOutputs& outputs,
            const RunFetches& fetches,
            const std::vector<::empiric::inner::tensor::Tensor>& results,
            const std::string& mode
        ) const;

      private:
        std::string OutputName(TF_Output output) const;

        const RunStatFormatter& formatter_;
        const ::empiric::inner::tensor::Formatter& tensor_formatter_;
        const ::empiric::inner::tensor::Writer& tensor_writer_;
        const ::empiric::inner::probe::Converter& converter_;
    };

}
