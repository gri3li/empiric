// The values of --input name=value of a run, read: the text as it is, from the
// file after @, from stdin for @-, or a tensor of a .npy or .pb file.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/run_inputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/tensor/parser.h"
#include "inner/tensor/reader.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunInputReader {
      public:
        // What it takes must outlive it.
        RunInputReader(
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::tensor::Reader& tensor_reader,
            const ::empiric::inner::tensor::Parser& tensor_parser
        )
            : mount_reader_(mount_reader)
            , tensor_reader_(tensor_reader)
            , tensor_parser_(tensor_parser) {}

        // Throws CLI::ValidationError for a value that does not fit.
        RunInputs Read(const RunSession& session, const std::vector<std::string>& inputs) const;

      private:
        // The name of a type, as TensorFlow tells it: float, double.
        static std::string TypeName(TF_DataType type);

        // The text of a value: as it is, from the file after @, or from stdin for
        // @-.
        std::string ValueText(const std::string& value) const;
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::tensor::Reader& tensor_reader_;
        const ::empiric::inner::tensor::Parser& tensor_parser_;
    };

}
