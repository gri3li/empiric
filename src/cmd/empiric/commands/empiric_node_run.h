// empiric node run <node> [--input name=value]... [--output name[=@file]]...
// [--debug[=<mode>]]: runs a node of a mount on its server and prints its
// outputs, or writes one to a file, .npy or .pb (tensor/file.h), for
// --output x:1=@x.npy: then it is not printed. --input x=@x.npy reads one
// back, of the type x takes. A node file starts
// with the shebang `#!/usr/bin/env -S empiric node run`, so
// `./y.pbtxt --input x=3` is the same.
//
// A run is this process: it reads graph.pbtxt once, opens its own session on
// the server of the mount and runs there. ps shows it, kill stops it. On
// SIGINT, SIGTERM or SIGHUP it closes its session first, as the server keeps
// the session of a client that is gone; SIGKILL leaves it there.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <charconv>
#include <csignal>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <pthread.h>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../stat.h"
#include "client/client.h"
#include "definition/definition.h"
#include "layout/layout.h"
#include "log/log.h"
#include "probe/probe.h"
#include "tensor/file.h"
#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/types.h"
#include "tf/status.h"
#include "tfdbg/tfdbg.h"
#include "walk/walk.h"

namespace empiric {

// What only empiric node run uses.
namespace run {

// A session on the server, closed once: by the end of the run, or by a
// signal on another thread while the run goes on.
class Session {
public:
    explicit Session(TF_Session* session)
        : session_(session) {}

    ~Session() {
        const std::lock_guard lock(mutex_);
        Close();
        tf::Status status;
        TF_DeleteSession(session_, status.get());
    }

    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    TF_Session* get() const { return session_; }

    // Closes the session, and so cancels its step, then calls `then` with the
    // session closed for good: nothing runs on it after.
    template <class Then>
    void CloseAnd(const Then& then) {
        const std::lock_guard lock(mutex_);
        Close();
        then();
    }

private:
    void Close() {
        if (!closed_) {
            tf::Status status;
            TF_CloseSession(session_, status.get());
            closed_ = true;
        }
    }

    std::mutex mutex_;
    TF_Session* session_;
    bool closed_ = false;
};

// The signals that end a run: Ctrl+C, kill, the close of a terminal.
inline sigset_t EndSignals() {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGHUP);
    return set;
}

// Blocks the signals that end a run, in this thread and the threads it makes
// after, such as those of TensorFlow: they wait for WatchSignals(). A signal
// ignored by the parent, as SIGINT of a job in the background, stays ignored.
inline void BlockSignals() {
    const sigset_t set = EndSignals();
    pthread_sigmask(SIG_BLOCK, &set, nullptr);
}

// On a signal of BlockSignals(), closes the session and ends the process with
// that signal, as it would have ended without this. A second signal ends it
// at once, if closing waits for a server that does not answer. The watcher
// does not own the session: the run closes it at its end, as without signals.
inline void WatchSignals(const std::shared_ptr<Session>& run) {
    std::thread([weak = std::weak_ptr<Session>(run)] {
        const sigset_t set = EndSignals();
        int signal = 0;
        if (sigwait(&set, &signal) != 0) {
            return;
        }
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
        std::signal(SIGHUP, SIG_DFL);
        pthread_sigmask(SIG_UNBLOCK, &set, nullptr);
        if (const std::shared_ptr<Session> session = weak.lock()) {
            session->CloseAnd([signal] { std::raise(signal); });
        }
        std::raise(signal);
    }).detach();
}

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
        TF_Session* made = TF_NewSession(graph_, session.get(), status.get());
        status.Check("session");
        session_ = std::make_shared<Session>(made);
    }

    ~Run() {
        // Under the lock of the session: while a signal closes it, the run
        // waits here and says nothing of its cancelled step.
        session_->CloseAnd([] {});
        session_.reset();
        TF_DeleteGraph(graph_);
    }

    const std::shared_ptr<Session>& session() const { return session_; }

    TF_Graph* graph() const { return graph_; }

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
            session_->get(),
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
    std::shared_ptr<Session> session_;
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

// The name in quotes after `before` in `message`: x of "tensor 'x' with".
// "" when there is none.
inline std::string Quoted(const std::string& message, const std::string& before) {
    const size_t at = message.find(before);
    if (at == std::string::npos) {
        return "";
    }
    const size_t open = at + before.size();
    const size_t close = message.find('\'', open);
    return close == std::string::npos ? "" : message.substr(open, close - open);
}

// The word after `before` in `message`, without a dot at its end: v of
// "uninitialized value v". "" when there is none.
inline std::string Word(const std::string& message, const std::string& before) {
    const size_t at = message.find(before);
    if (at == std::string::npos) {
        return "";
    }
    const size_t start = at + before.size();
    std::string word = message.substr(start, message.find_first_of(" \n", start) - start);
    while (!word.empty() && (word.back() == '.' || word.back() == ',')) {
        word.pop_back();
    }
    return word;
}

// What to do about an error of a run, for the errors a user meets first:
// The value of a placeholder as --input wants it: x=<float>, with its shape
// when it is known, x=<float [? 3]>.
inline std::string InputOf(const tensorflow::NodeDef& node) {
    const std::string type = walk::TypeOf(node);
    const std::string shape = walk::ShapeOf(node);
    return "--input " + node.name() + "=<" + (type.empty() ? "?" : type) +
        (shape.empty() || shape == "?" ? "" : " " + shape) + ">";
}

// What to do about an error of a run, for the errors a user meets first: for
// a placeholder with no value, an --input of each placeholder that the run of
// `starts` needs and `fed` does not give, as empiric node show --feeds finds them,
// "hint: --input x=<float> --input k=<int32 [3]>"; for a variable with no
// value, the node that sets it. "" for the others.
inline std::string Hint(
    const std::string& message,
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& starts,
    const std::set<std::string>& fed
) {
    const std::string placeholder = Quoted(message, "placeholder tensor '");
    if (!placeholder.empty()) {
        std::string inputs;
        bool named = false;
        for (const tensorflow::NodeDef* node : walk::Feeds(def, starts, fed)) {
            inputs += (inputs.empty() ? "" : " ") + InputOf(*node);
            named = named || node->name() == placeholder;
        }
        if (!named) {
            // Not found by the inputs, as a node of a function: by its name.
            for (const tensorflow::NodeDef& node : def.node()) {
                if (node.name() == placeholder) {
                    inputs += (inputs.empty() ? "" : " ") + InputOf(node);
                }
            }
        }
        return "hint: " + (inputs.empty() ? "--input " + placeholder + "=..." : inputs);
    }
    std::string variable = Word(message, "uninitialized value ");
    if (variable.empty()) {
        variable = Word(message, "Could not find variable ");
    }
    if (variable.empty()) {
        return "";
    }
    // The nodes that declare it: its name, or its shared_name.
    std::vector<std::string> declared;
    for (const tensorflow::NodeDef& node : def.node()) {
        if (node.name() == variable || definition::ResourceName(node) == variable) {
            declared.push_back(node.name());
        }
    }
    for (const tensorflow::NodeDef& node : def.node()) {
        const bool sets = node.op() == "Assign" || node.op() == "AssignVariableOp";
        if (!sets || node.input_size() == 0) {
            continue;
        }
        for (const std::string& name : declared) {
            if (definition::InputNode(node.input(0)) == name) {
                return "hint: " + variable + " has no value yet: run " +
                    layout::NodePath("", node.name()) + " first, it sets it";
            }
        }
    }
    return "hint: " + variable + " has no value yet: run a node that sets it, such as an Assign";
}

// The name of a type, as TensorFlow tells it: float, double.
inline std::string TypeName(TF_DataType type) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
}

// An --output split at its =@: "x:1=@x.npy" gives "x:1" and "x.npy"; "x" gives
// "x" and "", printed.
inline std::pair<std::string, std::string> OutputFile(const std::string& output) {
    const size_t at = output.find("=@");
    if (at == std::string::npos) {
        return {output, ""};
    }
    return {output.substr(0, at), output.substr(at + 2)};
}

inline std::string OutputName(TF_Output output) {
    return std::string(TF_OperationName(output.oper)) + ":" + std::to_string(output.index);
}

} // namespace run

inline CLI::App* EmpiricNodeRun(CLI::App& node) {
    CLI::App* command =
        node.add_subcommand("run", "Run a node on the server of its mount and print its outputs");
    // The values live as long as the command: its callback holds them.
    auto file = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto outputs = std::make_shared<std::vector<std::string>>();
    auto mode = std::make_shared<std::string>();
    command->add_option("node", *file, "A node file of nodes/ of a mount")
        ->type_name("<node>")
        ->required();
    command
        ->add_option(
            "-i,--input",
            *inputs,
            "A value for an output, such as a placeholder: x=3, x=1,2,3, x='[[1 2] [3 4]]', "
            "x=@file of text, .npy or .pb, x=@- for stdin"
        )
        ->type_name("<name>=<value>");
    command
        ->add_option(
            "-o,--output",
            *outputs,
            "More to print after the node: x for all the outputs of x, x:1 for one, ^x to run x "
            "and print nothing, x:1=@file.npy or .pb to write one to a file instead"
        )
        ->type_name("<name>");
    std::string modes;
    for (const probe::Mode& each : probe::kModes) {
        modes += std::string(modes.empty() ? "" : ", ") + each.name;
    }
    command
        ->add_flag(
            std::string("--debug{") + tfdbg::kDefault + "}",
            *mode,
            "Write a summary of each tensor for Debugger V2 of TensorBoard to the logdir of the "
            "mount: " +
                modes + "; " + tfdbg::kDefault + " when no mode is given"
        )
        ->type_name("<mode>")
        ->check([](const std::string& value) {
            try {
                probe::ModeOf(value, probe::kModes);
                return std::string();
            } catch (const std::invalid_argument& error) {
                return std::string(error.what());
            }
        });
    std::string stats;
    for (const probe::Mode& each : stat::Modes()) {
        stats += std::string(stats.empty() ? "" : ", ") + each.name;
    }
    auto summed = std::make_shared<std::string>();
    command
        ->add_flag(
            std::string("--stat{") + stat::kDefault + "}",
            *summed,
            "Print a sum of each output in place of its value, made on the server: " + stats +
                "; " + stat::kDefault + " when no mode is given"
        )
        ->type_name("<mode>")
        ->check([](const std::string& value) {
            try {
                probe::ModeOf(value, stat::Modes());
                return std::string();
            } catch (const std::invalid_argument& error) {
                return std::string(error.what());
            }
        });
    command->callback([file, inputs, outputs, mode, summed] {
        const client::NodeFile node = client::Locate(*file);
        if (!node.location.function.empty()) {
            throw std::runtime_error(*file + ": a node of a function is not run alone");
        }
        const tensorflow::GraphDef def = client::ReadGraph(node.root);
        // Before TensorFlow makes its threads, which take the mask.
        run::BlockSignals();
        const std::string server = client::Server(node.root);
        log::Info("run " + node.location.name + " on " + server);
        run::Run run(def, server);
        run::WatchSignals(run.session());

        std::vector<TF_Output> fetches;
        std::vector<TF_Operation*> targets;
        run.Name(node.location.name, fetches, targets);
        // The files of each fetch, none for one printed. An output to a file
        // is not printed, the node's own too; one may go to several files.
        std::vector<std::vector<std::string>> files(fetches.size());
        for (const std::string& output : *outputs) {
            const auto [name, path] = run::OutputFile(output);
            if (path.empty()) {
                run.Name(name, fetches, targets);
                files.resize(fetches.size());
                continue;
            }
            if (!tensor::IsFile(path)) {
                throw CLI::ValidationError("--output " + output + ": a file of .npy or .pb");
            }
            std::vector<TF_Output> one;
            std::vector<TF_Operation*> none;
            run.Name(name, one, none);
            if (one.size() != 1 || !none.empty()) {
                throw CLI::ValidationError(
                    "--output " + output + ": a file takes one output; " + name + " has " +
                    std::to_string(one.size()) + ", such as " + name + ":0=@" + path
                );
            }
            size_t at = 0;
            while (at < fetches.size() &&
                   (fetches[at].oper != one[0].oper || fetches[at].index != one[0].index)) {
                ++at;
            }
            if (at == fetches.size()) {
                fetches.push_back(one[0]);
                files.emplace_back();
            }
            files[at].push_back(path);
        }

        std::vector<TF_Output> fed;
        std::vector<tensor::Tensor> values;
        for (const std::string& input : *inputs) {
            const size_t equal = input.find('=');
            if (equal == std::string::npos) {
                throw CLI::ValidationError("--input " + input + ": not <name>=<value>");
            }
            std::vector<TF_Output> named;
            std::vector<TF_Operation*> none;
            const std::string name = input.substr(0, equal);
            run.Name(name.find(':') == std::string::npos ? name + ":0" : name, named, none);
            if (named.size() != 1) {
                throw CLI::ValidationError("--input " + name + ": not an output");
            }
            const std::string value = input.substr(equal + 1);
            const TF_DataType type = run::Run::Type(named[0]);
            try {
                if (value.starts_with('@') && tensor::IsFile(value.substr(1))) {
                    // A tensor of a file has its own type: it must be the one
                    // fed, as a run does not convert it.
                    tensor::Tensor loaded = tensor::Load(value.substr(1));
                    if (TF_TensorType(loaded.get()) != type) {
                        throw std::invalid_argument(
                            "the file has a tensor of " +
                            run::TypeName(TF_TensorType(loaded.get())) + ", " + name + " takes " +
                            run::TypeName(type)
                        );
                    }
                    values.push_back(std::move(loaded));
                } else {
                    values.push_back(tensor::Parse(run::ValueText(value), type));
                }
            } catch (const std::invalid_argument& error) {
                throw CLI::ValidationError("--input " + name + ": " + error.what());
            }
            fed.push_back(named[0]);
        }
        if (!mode->empty()) {
            std::vector<std::string> starts;
            for (TF_Output output : fetches) {
                starts.emplace_back(TF_OperationName(output.oper));
            }
            for (TF_Operation* target : targets) {
                starts.emplace_back(TF_OperationName(target));
            }
            std::set<std::string> given;
            for (TF_Output output : fed) {
                given.insert(TF_OperationName(output.oper));
            }
            const std::string logdir = client::Logdir(node.root);
            const std::string id = tfdbg::RunId(logdir);
            const std::string context = tfdbg::ContextId();
            const tfdbg::Instrumented added = tfdbg::Instrument(
                run.graph(),
                tfdbg::Needed(def, starts, given),
                probe::ModeOf(*mode, probe::kModes),
                logdir,
                id,
                context
            );
            tfdbg::WriteGraph(logdir, id, context, def, run.graph(), added.ops);
            targets.insert(targets.end(), added.targets.begin(), added.targets.end());
            log::Info(
                "debug " + *mode + ": " + std::to_string(added.tensors) + " tensors of " +
                std::to_string(added.ops.size()) + " nodes to " + logdir
            );
        }
        // What the run fetches: an output printed with --stat is its sum,
        // so only the sum comes; one the mode does not take runs as a target,
        // as without --stat, and is not fetched. `fetches` stays, for the
        // names, --debug and the hints.
        std::vector<TF_Output> fetched = fetches;
        std::vector<bool> untaken(fetches.size(), false);
        const int summing = summed->empty() ? 0 : probe::ModeOf(*summed, stat::Modes());
        if (summing != 0) {
            std::map<std::string, TF_Output> sums;
            for (size_t i = 0; i < fetches.size(); ++i) {
                if (!files[i].empty()) {
                    continue;
                }
                if (!probe::Takes(summing, fetches[i])) {
                    untaken[i] = true;
                    targets.push_back(fetches[i].oper);
                    fetched[i] = {nullptr, 0}; // not fetched
                    continue;
                }
                const std::string name = "empiric_stat/" +
                    std::string(TF_OperationName(fetches[i].oper)) + "/" +
                    std::to_string(fetches[i].index);
                if (!sums.contains(name)) {
                    sums[name] =
                        probe::Add(run.graph(), fetches[i], summing, static_cast<int>(i), name);
                }
                fetched[i] = sums[name];
            }
        }
        // What is fetched, and where each output's tensor is in the results.
        std::vector<TF_Output> asked;
        std::vector<size_t> at(fetches.size(), 0);
        for (size_t i = 0; i < fetched.size(); ++i) {
            if (fetched[i].oper != nullptr) {
                at[i] = asked.size();
                asked.push_back(fetched[i]);
            }
        }
        std::vector<TF_Tensor*> raw;
        raw.reserve(values.size());
        for (const tensor::Tensor& value : values) {
            raw.push_back(value.get());
        }

        std::vector<tensor::Tensor> results;
        try {
            results = run.Go(fed, raw, asked, targets);
        } catch (const tf::Error& error) {
            std::vector<std::string> starts = {node.location.name};
            for (const std::string& output : *outputs) {
                const std::string name = run::OutputFile(output).first;
                starts.push_back(
                    definition::InputNode(name.starts_with('^') ? name.substr(1) : name)
                );
            }
            std::set<std::string> given;
            for (const std::string& input : *inputs) {
                given.insert(definition::InputNode(input.substr(0, input.find('='))));
            }
            const std::string hint = run::Hint(error.what(), def, starts, given);
            if (hint.empty()) {
                throw;
            }
            throw tf::Error(std::string(error.what()) + "\n" + hint);
        }
        const auto printed = static_cast<size_t>(
            std::count_if(files.begin(), files.end(), [](const auto& each) { return each.empty(); })
        );
        for (size_t i = 0; i < fetches.size(); ++i) {
            if (untaken[i]) {
                std::printf(
                    "%s\n",
                    stat::Untaken(run::OutputName(fetches[i]), run::Run::Type(fetches[i]), *summed)
                        .c_str()
                );
                continue;
            }
            TF_Tensor* result = results[at[i]].get();
            if (summing != 0 && files[i].empty()) {
                std::printf(
                    "%s\n",
                    stat::Line(run::OutputName(fetches[i]), probe::Decode(summing, result)).c_str()
                );
                continue;
            }
            if (!files[i].empty()) {
                for (const std::string& path : files[i]) {
                    try {
                        tensor::Save(result, path);
                    } catch (const std::exception& error) {
                        throw std::runtime_error(run::OutputName(fetches[i]) + ": " + error.what());
                    }
                }
                continue;
            }
            const std::string text = tensor::Text(result);
            if (printed == 1) {
                std::fputs(text.c_str(), stdout);
            } else {
                // The name a label, the value data: neither is painted.
                std::printf("%s = %s", run::OutputName(fetches[i]).c_str(), text.c_str());
            }
        }
    });
    return command;
}

} // namespace empiric
