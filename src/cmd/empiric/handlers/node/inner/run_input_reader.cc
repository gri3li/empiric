#include "cmd/empiric/handlers/node/inner/run_input_reader.h"

#include <CLI/CLI.hpp>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "inner/tensor/writer.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::node {

    RunInputs RunInputReader::Read(
        const RunSession& session,
        const std::vector<std::string>& inputs
    ) const {
        RunInputs result;
        for (const std::string& input : inputs) {
            const size_t equal = input.find('=');
            if (equal == std::string::npos) {
                throw CLI::ValidationError("--input " + input + ": not <name>=<value>");
            }
            std::vector<TF_Output> named;
            std::vector<TF_Operation*> none;
            const std::string name = input.substr(0, equal);
            session.Name(name.find(':') == std::string::npos ? name + ":0" : name, named, none);
            if (named.size() != 1) {
                throw CLI::ValidationError("--input " + name + ": not an output");
            }
            const std::string value = input.substr(equal + 1);
            const TF_DataType type = TF_OperationOutputType(named[0]);
            try {
                if (value.starts_with('@') &&
                    ::empiric::inner::tensor::Writer::IsFile(value.substr(1))) {
                    // A tensor of a file has its own type: it must be the one
                    // fed, as a run does not convert it.
                    ::empiric::inner::tensor::Tensor loaded = tensor_reader_.Load(value.substr(1));
                    if (TF_TensorType(loaded.get()) != type) {
                        throw std::invalid_argument(
                            "the file has a tensor of " + TypeName(TF_TensorType(loaded.get())) +
                            ", " + name + " takes " + TypeName(type)
                        );
                    }
                    result.values.push_back(std::move(loaded));
                } else {
                    result.values.push_back(tensor_parser_.Parse(ValueText(value), type));
                }
            } catch (const std::invalid_argument& error) {
                throw CLI::ValidationError("--input " + name + ": " + error.what());
            }
            result.fed.push_back(named[0]);
        }

        return result;
    }

    std::string RunInputReader::ValueText(const std::string& value) const {
        if (!value.starts_with('@')) {
            return value;
        }
        if (value == "@-") {
            return {std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};
        }
        const std::filesystem::path path = value.substr(1);

        return mount_reader_.ReadFile(
            path.parent_path().empty() ? "." : path.parent_path(),
            path.filename()
        );
    }

    std::string RunInputReader::TypeName(TF_DataType type) {
        return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
    }

}
