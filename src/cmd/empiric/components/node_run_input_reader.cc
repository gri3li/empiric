#include "cmd/empiric/components/node_run_input_reader.h"

#include <CLI/CLI.hpp>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "client/client.h"
#include "tensor/file.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {
namespace {

// The name of a type, as TensorFlow tells it: float, double.
std::string TypeName(TF_DataType type) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
}

} // namespace

NodeRunInputs NodeRunInputReader::Read(
    const NodeRunSession& session,
    const std::vector<std::string>& inputs
) const {
    NodeRunInputs result;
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
            if (value.starts_with('@') && tensor::IsFile(value.substr(1))) {
                // A tensor of a file has its own type: it must be the one
                // fed, as a run does not convert it.
                tensor::Tensor loaded = tensor::Load(value.substr(1));
                if (TF_TensorType(loaded.get()) != type) {
                    throw std::invalid_argument(
                        "the file has a tensor of " + TypeName(TF_TensorType(loaded.get())) + ", " +
                        name + " takes " + TypeName(type)
                    );
                }
                result.values.push_back(std::move(loaded));
            } else {
                result.values.push_back(tensor::Parse(ValueText(value), type));
            }
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--input " + name + ": " + error.what());
        }
        result.fed.push_back(named[0]);
    }
    return result;
}

std::string NodeRunInputReader::ValueText(const std::string& value) const {
    if (!value.starts_with('@')) {
        return value;
    }
    if (value == "@-") {
        return {std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};
    }
    const std::filesystem::path path = value.substr(1);
    return client::ReadFile(path.parent_path().empty() ? "." : path.parent_path(), path.filename());
}

} // namespace empiric
