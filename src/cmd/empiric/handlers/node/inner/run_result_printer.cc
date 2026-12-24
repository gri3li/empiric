#include "cmd/empiric/handlers/node/inner/run_result_printer.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <stdexcept>

namespace empiric::cmd::empiric::handlers::node {

    void RunResultPrinter::Print(
        const RunOutputs& outputs,
        const RunFetches& fetches,
        const std::vector<::empiric::inner::tensor::Tensor>& results,
        const std::string& mode
    ) const {
        const auto printed = static_cast<size_t>(
            std::count_if(outputs.files.begin(), outputs.files.end(), [](const auto& each) {
                return each.empty();
            })
        );
        for (size_t i = 0; i < outputs.fetches.size(); ++i) {
            if (fetches.untaken[i]) {
                std::printf(
                    "%s\n",
                    formatter_
                        .Untaken(
                            OutputName(outputs.fetches[i]),
                            TF_OperationOutputType(outputs.fetches[i]),
                            mode
                        )
                        .c_str()
                );
                continue;
            }
            TF_Tensor* result = results[fetches.at[i]].get();
            if (fetches.summing != 0 && outputs.files[i].empty()) {
                std::printf(
                    "%s\n",
                    formatter_
                        .Line(
                            OutputName(outputs.fetches[i]),
                            converter_.Convert(fetches.summing, result)
                        )
                        .c_str()
                );
                continue;
            }
            if (!outputs.files[i].empty()) {
                for (const std::string& path : outputs.files[i]) {
                    try {
                        tensor_writer_.Save(result, path);
                    } catch (const std::exception& error) {
                        throw std::runtime_error(
                            OutputName(outputs.fetches[i]) + ": " + error.what()
                        );
                    }
                }
                continue;
            }
            const std::string text = tensor_formatter_.Format(result);
            if (printed == 1) {
                std::fputs(text.c_str(), stdout);
            } else {
                // The name a label, the value data: neither is painted.
                std::printf("%s = %s", OutputName(outputs.fetches[i]).c_str(), text.c_str());
            }
        }
    }

    std::string RunResultPrinter::OutputName(TF_Output output) const {
        return std::string(TF_OperationName(output.oper)) + ":" + std::to_string(output.index);
    }

}
