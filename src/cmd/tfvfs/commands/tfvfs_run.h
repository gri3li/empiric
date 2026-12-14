// tfvfs run <node> [-i name=value]... [-o name]...: runs a node of a mount on
// its server and prints its outputs. A node file starts with the shebang
// `#!/usr/bin/env -S tfvfs run`, so `./y.pbtxt -i x=3` is the same.
//
// A run is this process: it reads graph.pbtxt once, opens its own session on
// the server of the mount and runs there. ps shows it, kill stops it.

#pragma once

#include <CLI/CLI.hpp>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "google/protobuf/text_format.h"
#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tf/status.h"

namespace tfvfs {

// What only tfvfs run uses.
namespace run {

// The graph of the mount, imported once, and a session on its server.
class Run {
public:
    Run(const tensorflow::GraphDef& def, const std::string& server)
        : graph_(TF_NewGraph()) {
        const std::string bytes = def.SerializeAsString();
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_NewBufferFromString(bytes.data(), bytes.size()),
            TF_DeleteBuffer
        );
        const std::unique_ptr<TF_ImportGraphDefOptions, decltype(&TF_DeleteImportGraphDefOptions)>
            options(TF_NewImportGraphDefOptions(), TF_DeleteImportGraphDefOptions);
        tf::Status status;
        TF_GraphImportGraphDef(graph_, buffer.get(), options.get(), status.get());
        status.Check("graph.pbtxt");
        const std::unique_ptr<TF_SessionOptions, decltype(&TF_DeleteSessionOptions)> session(
            TF_NewSessionOptions(),
            TF_DeleteSessionOptions
        );
        TF_SetTarget(session.get(), server.c_str());
        session_ = TF_NewSession(graph_, session.get(), status.get());
        status.Check("session");
    }

    ~Run() {
        tf::Status status;
        TF_CloseSession(session_, status.get());
        TF_DeleteSession(session_, status.get());
        TF_DeleteGraph(graph_);
    }

    Run(const Run&) = delete;
    Run& operator=(const Run&) = delete;

    // The operation `name`. Throws CLI::ValidationError: a wrong name is a
    // wrong command line.
    TF_Operation* Operation(const std::string& name) const {
        TF_Operation* op = TF_GraphOperationByName(graph_, name.c_str());
        if (!op) {
            throw CLI::ValidationError("no node " + name);
        }
        return op;
    }

    // The outputs named as in an input of a NodeDef: "x:1" is one output,
    // "x" all the outputs of x. "^x" or a node with no outputs goes to
    // `targets`.
    void Name(
        const std::string& name,
        std::vector<TF_Output>& outputs,
        std::vector<TF_Operation*>& targets
    ) const {
        if (name.starts_with('^')) {
            targets.push_back(Operation(name.substr(1)));
            return;
        }
        const size_t colon = name.find(':');
        TF_Operation* op = Operation(name.substr(0, colon));
        if (colon != std::string::npos) {
            int index = 0;
            const char* end = name.data() + name.size();
            const auto [rest, error] = std::from_chars(name.data() + colon + 1, end, index);
            if (error != std::errc() || rest != end || index < 0 ||
                index >= TF_OperationNumOutputs(op)) {
                throw CLI::ValidationError("no output " + name);
            }
            outputs.push_back({op, index});
            return;
        }
        const int count = TF_OperationNumOutputs(op);
        if (count == 0) {
            targets.push_back(op);
        }
        for (int i = 0; i < count; ++i) {
            outputs.push_back({op, i});
        }
    }

    // The type of an output, which a value fed to it takes.
    static TF_DataType Type(TF_Output output) { return TF_OperationOutputType(output); }

    std::vector<tensor::Tensor>
    Go(const std::vector<TF_Output>& inputs,
       const std::vector<TF_Tensor*>& values,
       const std::vector<TF_Output>& outputs,
       const std::vector<TF_Operation*>& targets) {
        std::vector<TF_Tensor*> results(outputs.size(), nullptr);
        tf::Status status;
        TF_SessionRun(
            session_,
            nullptr,
            inputs.data(),
            values.data(),
            static_cast<int>(inputs.size()),
            outputs.data(),
            results.data(),
            static_cast<int>(outputs.size()),
            targets.data(),
            static_cast<int>(targets.size()),
            nullptr,
            status.get()
        );
        status.Check("run");
        std::vector<tensor::Tensor> tensors;
        tensors.reserve(results.size());
        for (TF_Tensor* result : results) {
            tensors.emplace_back(result, TF_DeleteTensor);
        }
        return tensors;
    }

private:
    TF_Graph* graph_;
    TF_Session* session_ = nullptr;
};

// The text of a value: as it is, from the file after @, or from stdin for @-.
inline std::string ValueText(const std::string& value) {
    if (!value.starts_with('@')) {
        return value;
    }
    if (value == "@-") {
        return {std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>()};
    }
    const std::filesystem::path path = value.substr(1);
    return client::ReadFile(path.parent_path().empty() ? "." : path.parent_path(), path.filename());
}

inline std::string OutputName(TF_Output output) {
    return std::string(TF_OperationName(output.oper)) + ":" + std::to_string(output.index);
}

} // namespace run

inline void TfvfsRun(CLI::App& tfvfs) {
    CLI::App* command = tfvfs.add_subcommand(
        "run",
        "runs a node of a mount on its server and prints its outputs:\n"
        "one alone as its value, more as <name>:<n> = <value>"
    );
    // The values live as long as the command: its callback holds them.
    auto file = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto outputs = std::make_shared<std::vector<std::string>>();
    command->add_option("node", *file, "a node file of nodes/ of a mount")
        ->type_name("<node>")
        ->required();
    command
        ->add_option(
            "-i,--input",
            *inputs,
            "a value for an output, such as a placeholder: x=3, x=1,2,3, x=[[1 2] [3 4]],\n"
            "x=@file, x=@- for stdin; of the type of that output"
        )
        ->type_name("<name>=<value>");
    command
        ->add_option(
            "-o,--output",
            *outputs,
            "more to print after the node: x for all the outputs of x, x:1 for one,\n"
            "^x to run x and print nothing"
        )
        ->type_name("<name>");
    command->callback([file, inputs, outputs] {
        const client::NodeFile node = client::Locate(*file);
        if (!node.location.function.empty()) {
            throw std::runtime_error(*file + ": a node of a function is not run alone");
        }
        tensorflow::GraphDef def;
        if (!google::protobuf::TextFormat::ParseFromString(
                client::ReadFile(node.root, "graph.pbtxt"),
                &def
            )) {
            throw std::runtime_error((node.root / "graph.pbtxt").string() + ": not a GraphDef");
        }
        run::Run run(def, client::Server(node.root));

        std::vector<TF_Output> fetches;
        std::vector<TF_Operation*> targets;
        run.Name(node.location.name, fetches, targets);
        for (const std::string& name : *outputs) {
            run.Name(name, fetches, targets);
        }

        std::vector<TF_Output> fed;
        std::vector<tensor::Tensor> values;
        for (const std::string& input : *inputs) {
            const size_t equal = input.find('=');
            if (equal == std::string::npos) {
                throw CLI::ValidationError("-i " + input + ": not <name>=<value>");
            }
            std::vector<TF_Output> named;
            std::vector<TF_Operation*> none;
            const std::string name = input.substr(0, equal);
            run.Name(name.find(':') == std::string::npos ? name + ":0" : name, named, none);
            if (named.size() != 1) {
                throw CLI::ValidationError("-i " + name + ": not an output");
            }
            try {
                values.push_back(
                    tensor::Parse(run::ValueText(input.substr(equal + 1)), run::Run::Type(named[0]))
                );
            } catch (const std::invalid_argument& error) {
                throw CLI::ValidationError("-i " + name + ": " + error.what());
            }
            fed.push_back(named[0]);
        }
        std::vector<TF_Tensor*> raw;
        raw.reserve(values.size());
        for (const tensor::Tensor& value : values) {
            raw.push_back(value.get());
        }

        const std::vector<tensor::Tensor> results = run.Go(fed, raw, fetches, targets);
        for (size_t i = 0; i < results.size(); ++i) {
            const std::string text = tensor::Text(results[i].get());
            if (results.size() == 1) {
                std::fputs(text.c_str(), stdout);
            } else {
                std::printf("%s = %s", run::OutputName(fetches[i]).c_str(), text.c_str());
            }
        }
    });
}

} // namespace tfvfs
